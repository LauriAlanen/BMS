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

def render_flags(flags_int):
    FLAG_MAP = {
        0: ("Overvoltage", "Overvoltage", "error"),
        1: ("Undervoltage", "Undervoltage", "error"),
        2: ("Overcurrent", "Overcurrent", "error"),
        3: ("Overtemp", "Overtemp", "error"),
        4: ("Undertemp", "Undertemp", "error"),
        5: ("Charging", "Charging", "success"),
        6: ("Discharging", "Discharging", "success"),
        7: ("Mode Off", "Mode Off", "warning"),
        8: ("Restart Required", "Restart Required", "warning"),
    }
    
    found_any = False
    # Use standard columns here, handled by the parent fragment
    cols = st.columns(len(FLAG_MAP))
    
    for bit, (label, tooltip, color) in FLAG_MAP.items():
        if (flags_int >> bit) & 1:
            found_any = True
            if color == "error":
                st.error(f"{label}", icon="⚠️")
            elif color == "warning":
                st.warning(f"{label}", icon="🛑")
            else:
                st.success(f"{label}", icon="✅")
    
    if not found_any:
        st.info("System Idle / OK")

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
    return InfluxDBClient(url=INFLUX_URL, token=INFLUX_TOKEN, org=INFLUX_ORG)

st.set_page_config(page_title="Manhattan BMS", layout="wide")
st.title("🔋 BMS Control Panel")

client = get_shared_modbus_client()
influx = get_influx_client()
write_api = influx.write_api(write_options=SYNCHRONOUS)
bms_units = [BMS(client, slave_id) for slave_id in SLAVE_IDS]

@st.fragment(run_every=1)
def bms_dashboard_loop():
    cols = st.columns(len(bms_units))

    for i, bms in enumerate(bms_units):
        with cols[i]:
            data = bms.fetch_data()
            
            if data:
                st.divider()
                st.markdown("#### 🚦 System Status")
                render_flags(data['flags'])

                st.markdown(f"### BMS {bms.slave_id} :green[ONLINE]")
                
                try:
                    p = bms.get_influx_point()
                    write_api.write(bucket=INFLUX_BUCKET, org=INFLUX_ORG, record=p)
                except:
                    pass

                with st.container(border=True):
                    st.markdown("#### ⚡ Quick Controls")
                    c_mode = st.columns(1)[0]
                    
                    with c_mode:
                        b1, b2, b3, b4 = st.columns(4)
                        if b1.button("Reset", key=f"r{bms.slave_id}"): bms.set_bms_mode(0)
                        if b2.button("Charge", key=f"c{bms.slave_id}"): bms.set_bms_mode(1)
                        if b3.button("Discharge", key=f"d{bms.slave_id}"): bms.set_bms_mode(2)
                        if b4.button("Off", key=f"o{bms.slave_id}"): bms.set_bms_mode(3)

                    st.divider()

                    m1, m2, m3, m4, m5 = st.columns(5)
                    m1.metric("SoC", f"{data['soc']}%")
                    m2.metric("Current", f"{data['current_a']} A")
                    m3.metric("Pack Voltage", f"{data['pack_voltage']:.2f} V")
                    m4.metric("Max Temp", f"{max(data['temps_c'])}°C")
                    m5.metric("Min Temp", f"{min(data['temps_c'])}°C")
                    
                    st.bar_chart(data['cells'])
                
                with st.expander("⚙️ Advanced Configuration"):
                    curr_conf = bms.fetch_config()

                    if curr_conf:
                        with st.form(key=f"conf_form_{bms.slave_id}"):
                            
                            st.markdown("#### 🔋 OCV & Capacity")
                            c1, c2, c3, c4, c5 = st.columns(5)
                            new_cap = c1.number_input("Battery Capacity (mAh)", value=curr_conf['capacity_mAh'], step=100)
                            new_quiet = c2.number_input("Idle Current Threshold (mA)", value=curr_conf['ocv_quiet_mA'], step=10)
                            new_settle = c3.number_input("Settling Time (ms)", value=curr_conf['ocv_settling_ms'], step=1000)
                            new_rest_top = c4.number_input("Resting Voltage Top (mV)", value=curr_conf['ocv_rest_top'], step=50)
                            new_rest_bot = c5.number_input("Resting Voltage Bottom (mV)", value=curr_conf['ocv_rest_bot'], step=50)

                            st.divider()

                            st.markdown("#### 🛡️ Safety Thresholds")
                            c6, c7, c8 = st.columns(3)
                            new_ov = c6.number_input("Overvoltage Limit (mV)", value=curr_conf['ov_limit_mV'], step=50)
                            new_uv = c7.number_input("Undervoltage Limit (mV)", value=curr_conf['uv_limit_mV'], step=50)
                            new_oc_adc = c8.number_input("Overcurrent (ADC Raw)", value=curr_conf['oc_thresh_adc'], step=100)
                            
                            st.divider()

                            st.markdown("#### ⚙️ System Logic")
                            c9, c10, c11, c12 = st.columns(4)
                            new_loop = c9.number_input("Measurement Loop (ms)", value=curr_conf['slow_loop_ms'], step=100)
                            new_retry = c10.number_input("Recovery Retries", value=curr_conf['oc_retry'], step=1)
                            new_cool = c11.number_input("Recovery Cooldown (ms)", value=curr_conf['oc_cooldown_ms'], step=500)
                            new_healthy = c12.number_input("Required Healthy State (ms)", value=curr_conf['healthy_state_ms'], step=1000)
                            
                            st.write("")

                            if st.form_submit_button("💾 Save All Settings to Device", type="primary"):
                                new_conf = {
                                    'mosfet_control': curr_conf['mosfet_control'],
                                    'capacity_mAh': int(new_cap),
                                    'ocv_quiet_mA': int(new_quiet),
                                    'ocv_settling_ms': int(new_settle),
                                    'ocv_rest_top': int(new_rest_top),
                                    'ocv_rest_bot': int(new_rest_bot),
                                    'ov_limit_mV': int(new_ov),
                                    'uv_limit_mV': int(new_uv),
                                    'oc_thresh_adc': int(new_oc_adc),
                                    'slow_loop_ms': int(new_loop),
                                    'oc_retry': int(new_retry),
                                    'oc_cooldown_ms': int(new_cool),
                                    'healthy_state_ms': int(new_healthy)
                                }
                                
                                if bms.write_config(new_conf):
                                    st.success("Configuration Saved Successfully!")
                                else:
                                    st.error("Failed to write configuration.")
                    else:
                        st.warning("Could not read configuration from BMS.")

            else:
                st.markdown(f"### BMS {bms.slave_id} :red[OFFLINE]")
                st.warning("⚠️ Communication Lost. Retrying...")

bms_dashboard_loop()