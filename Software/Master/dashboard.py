import streamlit as st
import time
from pymodbus.client import ModbusSerialClient
from influxdb_client import InfluxDBClient
from influxdb_client.client.write_api import SYNCHRONOUS
from bms_driver import BMS

# --- Configuration ---
PORT = '/dev/ttyUSB0'
BAUDRATE = 9600
SLAVE_IDS = [1]

INFLUX_URL = "http://influxdb:8086"
INFLUX_TOKEN = "manhattan-project"
INFLUX_ORG = "project-manhattan"
INFLUX_BUCKET = "bms_data"

@st.cache_resource
def get_shared_modbus_client():
    client = ModbusSerialClient(port=PORT, baudrate=BAUDRATE, timeout=1)
    if client.connect():
        print(f"✅ Hardware Connection Established on {PORT}")
    else:
        print(f"❌ Failed to acquire lock on {PORT}")
    return client

@st.cache_resource
def get_influx_client():
    return InfluxDBClient(url=INFLUX_URL, token=INFLUX_TOKEN, org="project-manhattan")

client = get_shared_modbus_client()
influx = get_influx_client()
write_api = influx.write_api(write_options=SYNCHRONOUS)

bms_units = [BMS(client, slave_id) for slave_id in SLAVE_IDS]

st.set_page_config(page_title="Manhattan BMS", layout="wide")
st.title("🔋 BMS Command Center")

cols = st.columns(len(bms_units))

for i, bms in enumerate(bms_units):
    with cols[i]:
        data = bms.fetch_data()
        
        if data:
            st.markdown(f"### BMS {bms.slave_id} :green[ONLINE]")
        else:
            st.markdown(f"### BMS {bms.slave_id} :red[OFFLINE]")

        if data:
            p = bms.get_influx_point()
            write_api.write(bucket=INFLUX_BUCKET, org=INFLUX_ORG, record=p)

            with st.container(border=True):
                c_ctrl, c_ov, c_uv = st.columns(3)
                
                with c_ctrl:
                    st.caption("MOSFET Control")
                    b1, b2, b3 = st.columns(3)
                    if b1.button("RST", key=f"r{bms.slave_id}"): bms.set_mosfet_mode(0)
                    if b1.button("CHG", key=f"c{bms.slave_id}"): bms.set_mosfet_mode(1)
                    if b2.button("DSG", key=f"d{bms.slave_id}"): bms.set_mosfet_mode(2)
                    if b3.button("OFF", key=f"o{bms.slave_id}"): bms.set_mosfet_mode(3)

                with c_ov:
                    st.caption("Over Voltage (mV)")
                    ov = st.number_input("##", value=4200, step=50, key=f"ov_{bms.slave_id}", label_visibility="collapsed")
                    if st.button("Set", key=f"sov_{bms.slave_id}"): bms.set_ov_limit(ov)

                with c_uv:
                    st.caption("Under Voltage (mV)")
                    uv = st.number_input("##", value=2500, step=50, key=f"uv_{bms.slave_id}", label_visibility="collapsed")
                    if st.button("Set", key=f"suv_{bms.slave_id}"): bms.set_uv_limit(uv)

                st.divider()
                m1, m2, m3, m4 = st.columns(4)
                m1.metric("SoC", f"{data['soc']}%")
                m2.metric("Current", f"{data['current_a']} A")
                m3.metric("Pack Voltage", f"{data['pack_voltage']:.2f} V")
                m4.metric("Max Temp", f"{max(data['temps_c'])}°C")
                m4.metric("Min Temp", f"{min(data['temps_c'])}°C")

                st.bar_chart(data['cells'])
            
        else:
            # 4. Failure Path
            st.warning("⚠️ Communication Lost. Retrying...")

# --- Auto-Refresh ---
time.sleep(1)
st.rerun()