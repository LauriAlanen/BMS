import time
import logging
from pymodbus.client import ModbusSerialClient
from influxdb_client import InfluxDBClient, Point
from influxdb_client.client.write_api import SYNCHRONOUS

PORT = '/dev/ttyUSB0'
SLAVE_IDS = [1]
BAUDRATE = 9600

BMS_MAX_CELLS = 4
BMS_MAX_TEMP_SENSORS = 2
TOTAL_REGISTERS = 1 + BMS_MAX_CELLS + 1 + BMS_MAX_TEMP_SENSORS + 1 # Match the struct at bms.h, this is so clunky should be reworked

INFLUX_URL = "http://influxdb:8086"
INFLUX_TOKEN = "manhattan-project"
INFLUX_ORG = "project-manhattan"
INFLUX_BUCKET = "bms_data"

def get_signed_number(number):
    # Convert 16-bit unsigned to signed
    return number if number < 0x8000 else number - 0x10000

def parse_and_create_point(registers, slave_id):
    bms_id = registers[0]
    
    p = Point("bms_measurement").tag("bms_id", str(bms_id))

    cell_start_idx = 1
    for i in range(BMS_MAX_CELLS):
        val = registers[cell_start_idx + i] / 1000.0 # Convert from mV to V
        p.field(f"cell_voltage_{i+1}_v", val)

    current_idx = cell_start_idx + BMS_MAX_CELLS
    p.field("current_a", get_signed_number(registers[current_idx]) / 1000.0) # Convert from mA to A

    temp_start_idx = current_idx + 1
    for i in range(BMS_MAX_TEMP_SENSORS):
        val = get_signed_number(registers[temp_start_idx + i]) / 100.0 # Divide by 100 to get float value
        p.field(f"temp_{i+1}_c", val)

    soc_start_idx = temp_start_idx + BMS_MAX_TEMP_SENSORS
    val = registers[soc_start_idx] / 100
    p.field("soc_percentage", val)
    
    return p

def main():
    client = ModbusSerialClient(port=PORT, baudrate=BAUDRATE, timeout=1)
    
    influx = InfluxDBClient(url=INFLUX_URL, token=INFLUX_TOKEN, org=INFLUX_ORG)
    write_api = influx.write_api(write_options=SYNCHRONOUS)

    logging.basicConfig(level=logging.INFO)
    logger = logging.getLogger("BMS_Poller")

    logger.info("Starting BMS Poller...")

    while True:
        if not client.connect():
            logger.error("Failed to connect to Serial Port")
            time.sleep(5)
            continue

        for slave in SLAVE_IDS:
            try:
                rr = client.read_input_registers(address=0, count=TOTAL_REGISTERS, device_id=slave)
                
                if rr.isError():
                    logger.warning(f"Error reading Slave {slave}: {rr}")
                    continue

                point = parse_and_create_point(rr.registers, slave)
                write_api.write(bucket=INFLUX_BUCKET, org=INFLUX_ORG, record=point)
                logger.info(f"Pushed data for BMS {rr.registers[0]} (Slave {slave})")

            except Exception as e:
                logger.error(f"Exception on Slave {slave}: {e}")
            
            time.sleep(0.1)

        client.close() 
        time.sleep(5)

if __name__ == "__main__":
    main()
