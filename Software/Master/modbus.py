import streamlit as st
import time
import logging
from pymodbus.client import ModbusSerialClient
from influxdb_client import InfluxDBClient, Point
from influxdb_client.client.write_api import SYNCHRONOUS

# --- Configuration ---
PORT = '/dev/ttyUSB0'
SLAVE_ID = 1
BAUDRATE = 9600

# BMS Constants (Matching your bms.h)
BMS_MAX_CELLS = 4
BMS_MAX_TEMP_SENSORS = 2
TOTAL_REGISTERS = 1 + BMS_MAX_CELLS + 1 + BMS_MAX_TEMP_SENSORS + 1

# Modbus Control Registers (Writeable)
REG_CTRL_MOSFET = 0
REG_CTRL_OV     = 1
REG_CTRL_UV     = 2

# InfluxDB Config (Updated for Docker service name)
INFLUX_URL = "http://influxdb:8086" 
INFLUX_TOKEN = "manhattan-project-token"
INFLUX_ORG = "project-manhattan"
INFLUX_BUCKET = "bms_data"

# --- Setup Session State (Singleton Connections) ---
if 'client' not in st.session_state:
    st.session_state.client = ModbusSerialClient(port=PORT, baudrate=BAUDRATE, timeout=1)

if 'influx' not in st.session_state:
    st.session_state.influx = InfluxDBClient(url=INFLUX_URL, token=INFLUX_TOKEN, org=INFLUX_ORG)
    st.session_state.write_api = st.session_state.influx.write_api(write_options=SYNCHRONOUS)

# --- Helper Functions ---
def get_signed_number(number):
    return number if number < 0x8000 else number - 0x10000

def parse_and_create_point(registers, slave_id):
    """
    Your exact parsing logic to ensure Grafana compatibility
    """
    bms_id = registers[0]
    p = Point("bms_measurement").tag("bms_id", str(bms_id))

    # 1. Cell Voltages
    cell_start_idx = 1
    for i in range(BMS_MAX_CELLS):
        val = registers[cell_start_idx + i] / 1000.0
        p.field(f"cell_voltage_{i+1}_v", val)

    # 2. Current
    current_idx = cell_start_idx + BMS_MAX_CELLS
    p.field("current_a", get_signed_number(registers[current_idx]) / 1000.0)

    # 3. Temperatures
    temp_start_idx = current_idx + 1
    for i in range(BMS_MAX_TEMP_SENSORS):
        val = get_signed_number(registers[temp_start_idx + i]) / 100.0
        p.field(f"temp_{i+1}_c", val)

    # 4. SoC
    soc_start_idx = temp_start_idx + BMS_MAX_TEMP_SENSORS
    val = registers[soc_start_idx] / 100.0 # Note: Scaled by 100 in C
    p.field("soc_percentage", val)
    
    return p

def write_register(address, value):
    try:
        client = st.session_state.client
        if not client.connect():
             st.error("⚠️ Port Busy / Disconnected")
             return
        client.write_register(address, value, slave=SLAVE_ID)
        st.toast(f"✅ Wrote {value} to Reg {address}", icon="💾")
    except Exception as e:
        st.error(f"Write Error: {e}")

# --- UI Layout ---
st.set_page_config(page_title="Manhattan BMS", layout="wide")
st.title("🔋 BMS Command Center")

# 1. CONTROLS (Top Section)
col1, col2, col3 = st.columns(3)

with col1:
    st.subheader("⚡ MOSFET Control")
    c1, c2, c3 = st.columns(3)
    if c1.button("RESET", use_container_width=True):
        write_register(REG_CTRL_MOSFET, 0)
    if c2.button("DISCHARGE", type="primary", use_container_width=True):
        write_register(REG_CTRL_MOSFET, 2)
    if c3.button("OFF", type="primary", use_container_width=True):
        write_register(REG_CTRL_MOSFET, 3)

with col2:
    st.subheader("🛡️ Over Voltage (mV)")
    new_ov = st.number_input("Limit", value=4200, step=50, label_visibility="collapsed")
    if st.button("Set OV Limit", use_container_width=True):
        write_register(REG_CTRL_OV, int(new_ov))

with col3:
    st.subheader("🛡️ Under Voltage (mV)")
    new_uv = st.number_input("Limit", value=2500, step=50, label_visibility="collapsed")
    if st.button("Set UV Limit", use_container_width=True):
        write_register(REG_CTRL_UV, int(new_uv))

st.divider()

# 2. DATA POLLING & VISUALIZATION
try:
    client = st.session_state.client
    # connect() returns True if successful or already connected
    if client.connect():
        # Read Data
        rr = client.read_input_registers(0, TOTAL_REGISTERS, slave=SLAVE_ID)
        
        if not rr.isError():
            regs = rr.registers
            
            # A. Push to InfluxDB (Using YOUR logic)
            point = parse_and_create_point(regs, SLAVE_ID)
            st.session_state.write_api.write(bucket=INFLUX_BUCKET, org=INFLUX_ORG, record=point)
            
            # B. Parse locally for UI Display
            # (We re-parse slightly just for the UI widgets)
            cell_start = 1
            cells = [regs[cell_start+i]/1000.0 for i in range(BMS_MAX_CELLS)]
            current = get_signed_number(regs[cell_start+BMS_MAX_CELLS]) / 1000.0
            temps = [get_signed_number(regs[cell_start+BMS_MAX_CELLS+1+i])/100.0 for i in range(BMS_MAX_TEMP_SENSORS)]
            soc = regs[cell_start+BMS_MAX_CELLS+1+BMS_MAX_TEMP_SENSORS] / 100.0

            # C. Render UI Metrics
            m1, m2, m3, m4 = st.columns(4)
            m1.metric("SoC", f"{soc:.1f}%", border=True)
            m2.metric("Current", f"{current:.2f} A", border=True)
            m3.metric("Pack Voltage", f"{sum(cells):.2f} V", border=True)
            m4.metric("Max Cell Temp", f"{max(temps):.1f} °C", border=True)

            # Cell Voltage Chart
            st.subheader("Cell Voltages")
            st.bar_chart(cells)
            
        else:
            st.warning(f"Modbus Read Error: {rr}")
    else:
        st.error("Failed to connect to /dev/ttyUSB0")

except Exception as e:
    st.error(f"System Error: {e}")

time.sleep(2)
st.rerun()