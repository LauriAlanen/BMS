import time
import logging
import random
import math
from influxdb_client import InfluxDBClient, Point
from influxdb_client.client.write_api import SYNCHRONOUS

# --- CONFIGURATION ---
PORT = '/dev/ttyUSB0' 
SLAVE_IDS = [1, 2, 3] # Simulating 3 distinct batteries
BAUDRATE = 9600

# Struct constants
BMS_MAX_CELLS = 4
BMS_MAX_TEMP_SENSORS = 2
TOTAL_REGISTERS = 1 + BMS_MAX_CELLS + 1 + BMS_MAX_TEMP_SENSORS # 8 regs

INFLUX_URL = "http://gitlab.local:8086"
INFLUX_TOKEN = "manhattan-project"
INFLUX_ORG = "project-manhattan"
INFLUX_BUCKET = "bms_data"

# --- MOCK CLASSES ---
class MockRegisterResponse:
    def __init__(self, registers):
        self.registers = registers

    def isError(self):
        return False

class MockModbusClient:
    def __init__(self, port, baudrate, timeout):
        self.connected = False
        logging.info(f"Initialized Mock Client on virtual {port}")

    def connect(self):
        self.connected = True
        return True

    def close(self):
        self.connected = False

    def read_input_registers(self, address, count, device_id):
        # Generate fake data based on time
        t = time.time()
        regs = []

        # 1. BMS ID (Reg 0)
        regs.append(device_id)

        # 2. Cell Voltages (Reg 1-4)
        # Simulate 3.2V - 4.2V range (320 - 420)
        for i in range(BMS_MAX_CELLS):
            base_volts = 370 # 3.7V nominal
            
            # UNIQUE FREQUENCY & PHASE:
            # Different speed for every cell (i) and every device (device_id)
            freq_offset = (device_id * 0.13) + (i * 0.07)
            phase_offset = device_id * 5.5
            
            # Combine a main wave with a faster jitter wave
            main_wave = math.sin((t * 0.2) + phase_offset) * 40 
            fast_wave = math.sin((t * (1.5 + freq_offset))) * 10
            noise = random.randint(-5, 5)
            
            val = int(base_volts + main_wave + fast_wave + noise)
            # Clamp to realistic bounds (2.5V to 4.5V)
            val = max(250, min(450, val))
            regs.append(val)

        # 3. Current (Reg 5)
        # Create a slow charge/discharge cycle unique to each device
        cycle_speed = 0.05 + (device_id * 0.02)
        cycle_pos = math.sin(t * cycle_speed)
        
        # Base amperage follows the cycle (-10A to +10A)
        amp_base = cycle_pos * 1000 
        
        # Add significant noise (spikes)
        noise = random.randint(-150, 150)
        current_raw = int(amp_base + noise)
        
        # Convert to unsigned 16-bit
        regs.append(current_raw if current_raw >= 0 else (0x10000 + current_raw))

        # 4. Temperatures (Reg 6-7)
        # Simulate 20C - 45C range, reacting slightly to current flow (heat)
        for i in range(BMS_MAX_TEMP_SENSORS):
            # If current is high (abs), temp rises slightly
            heat_factor = abs(current_raw) / 500.0 
            
            base_temp = 2500 + (device_id * 200) # Different base temps
            slow_drift = math.sin((t * 0.01) + (device_id + i)) * 500
            
            temp_raw = int(base_temp + slow_drift + heat_factor + random.randint(-20, 20))
            regs.append(temp_raw if temp_raw >= 0 else (0x10000 + temp_raw))

        return MockRegisterResponse(regs)

# --- PROCESSING LOGIC ---
def get_signed_number(number):
    return number if number < 0x8000 else number - 0x10000

def parse_and_create_point(registers, slave_id):
    bms_id = registers[0]
    
    # Tag by BMS ID so we can filter in Grafana
    p = Point("bms_measurement").tag("bms_id", str(bms_id))

    # Parse Cells (Indices 1 to 4)
    cell_start_idx = 1
    for i in range(BMS_MAX_CELLS):
        val = registers[cell_start_idx + i] / 100.0
        p.field(f"cell_voltage_{i+1}_v", val)

    # Parse Current (Index 5)
    current_idx = cell_start_idx + BMS_MAX_CELLS
    p.field("current_a", get_signed_number(registers[current_idx]) / 100.0)

    # Parse Temps (Indices 6 to 7)
    temp_start_idx = current_idx + 1
    for i in range(BMS_MAX_TEMP_SENSORS):
        val = get_signed_number(registers[temp_start_idx + i]) / 100.0
        p.field(f"temp_{i+1}_c", val)

    return p

def main():
    client = MockModbusClient(port=PORT, baudrate=BAUDRATE, timeout=1)
    
    influx = InfluxDBClient(url=INFLUX_URL, token=INFLUX_TOKEN, org=INFLUX_ORG)
    write_api = influx.write_api(write_options=SYNCHRONOUS)

    logging.basicConfig(level=logging.INFO, format='%(asctime)s - %(message)s')
    logger = logging.getLogger("BMS_Poller")
    logger.info("Starting BMS Mock Poller...")

    while True:
        if not client.connect():
            logger.error("Failed to connect")
            time.sleep(5)
            continue

        for slave in SLAVE_IDS:
            try:
                rr = client.read_input_registers(address=0, count=TOTAL_REGISTERS, device_id=slave)
                
                point = parse_and_create_point(rr.registers, slave)
                write_api.write(bucket=INFLUX_BUCKET, org=INFLUX_ORG, record=point)
                logger.info(f"Pushed data for BMS {rr.registers[0]}")
                
            except Exception as e:
                logger.error(f"Exception on Slave {slave}: {e}")
            
            time.sleep(0.1)

        client.close() 
        time.sleep(2)

if __name__ == "__main__":
    main()