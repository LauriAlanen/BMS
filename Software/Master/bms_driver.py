import time
from influxdb_client import Point
from pymodbus.constants import Endian
from pymodbus.payload import BinaryPayloadBuilder, BinaryPayloadDecoder

class BMS:
    # --- Write Register Map ---
    # This must always match to BMS_input_t in the BMS
    REG_MOSFET_CTRL    = 0
    REG_SLOW_LOOP      = 1
    REG_OCV_QUIET      = 2
    REG_OCV_TOP        = 3
    REG_OCV_BOT        = 4
    REG_CAPACITY       = 5  # 32-bit (5-6)
    REG_SETTLING       = 7
    REG_OV_LIMIT       = 8
    REG_UV_LIMIT       = 9
    REG_OC_THRESH      = 10
    REG_OC_RETRY       = 11
    REG_OC_COOLDOWN    = 12
    REG_HEALTHY_STATE  = 13 # 32-bit (13-14)
    
    # --- Configuration ---
    READ_LEN_TELEMETRY = 11
    READ_LEN_CONFIG    = 15
    MAX_CELLS = 4
    MAX_TEMPS = 2

    def __init__(self, client, slave_id):
        self.client = client
        self.slave_id = slave_id
        self.last_data = {}

    def _to_signed(self, val):
        return val if val < 0x8000 else val - 0x10000

    def fetch_data(self, st=None):
        data = self._read_telemetry()
        if data:
            self.last_data = data
            return data

        self._reconnect()
        data = self._read_telemetry()
        
        if data:
            self.last_data = data
            return data
            
        return None

    def _read_telemetry(self):
        try:
            if not self.client.connected:
                self.client.connect()

            rr = self.client.read_input_registers(address=0, count=self.READ_LEN_TELEMETRY, slave=self.slave_id)
            if rr.isError():
                return None
            
            decoder = BinaryPayloadDecoder.fromRegisters(
                rr.registers, 
                byteorder=Endian.BIG, 
                wordorder=Endian.LITTLE
            )            

            data = {}
            data["id"] = decoder.decode_16bit_uint()
            data["cells"] = [decoder.decode_16bit_uint() / 1000.0 for _ in range(self.MAX_CELLS)]
            data["current_a"] = self._to_signed(decoder.decode_16bit_uint()) / 1000.0
            data["temps_c"] = [self._to_signed(decoder.decode_16bit_uint()) / 100.0 for _ in range(self.MAX_TEMPS)]
            data["soc"] = decoder.decode_16bit_uint() / 100.0
            data["flags"] = decoder.decode_32bit_uint()
            
            data["pack_voltage"] = sum(data["cells"])
            data["max_cell_v"] = max(data["cells"]) if data["cells"] else 0
            data["min_cell_v"] = min(data["cells"]) if data["cells"] else 0
            
            return data
        except Exception:
            return None
        
    def fetch_config(self):
        if not self.client.connected: 
            self.client.connect()
        
        rr = self.client.read_holding_registers(address=0, count=self.READ_LEN_CONFIG, slave=self.slave_id)
        decoder = BinaryPayloadDecoder.fromRegisters(
            rr.registers, 
            byteorder=Endian.BIG, 
            wordorder=Endian.LITTLE
        )

        cfg = {}
        cfg['mosfet_control']   = decoder.decode_16bit_uint() 
        cfg['slow_loop_ms']     = decoder.decode_16bit_uint() 
        cfg['ocv_quiet_mA']     = decoder.decode_16bit_uint() 
        cfg['ocv_rest_top']     = decoder.decode_16bit_uint() 
        cfg['ocv_rest_bot']     = decoder.decode_16bit_uint() 
        cfg['capacity_mAh']     = decoder.decode_32bit_uint()
        cfg['ocv_settling_ms']  = decoder.decode_16bit_uint()
        cfg['ov_limit_mV']      = decoder.decode_16bit_uint()
        cfg['uv_limit_mV']      = decoder.decode_16bit_uint() 
        cfg['oc_thresh_adc']    = decoder.decode_16bit_uint()
        cfg['oc_retry']         = decoder.decode_16bit_uint()
        cfg['oc_cooldown_ms']   = decoder.decode_16bit_uint()
        cfg['healthy_state_ms'] = decoder.decode_32bit_uint()
        return cfg
        
    def write_config(self, cfg_dict):
        builder = BinaryPayloadBuilder(byteorder=Endian.BIG, wordorder=Endian.LITTLE)
        
        builder.add_16bit_uint(cfg_dict.get('mosfet_control', 0))
        builder.add_16bit_uint(cfg_dict['slow_loop_ms'])
        builder.add_16bit_uint(cfg_dict['ocv_quiet_mA'])
        builder.add_16bit_uint(cfg_dict['ocv_rest_top'])
        builder.add_16bit_uint(cfg_dict['ocv_rest_bot'])
        builder.add_32bit_uint(cfg_dict['capacity_mAh']) # 32-bit
        builder.add_16bit_uint(cfg_dict['ocv_settling_ms'])
        builder.add_16bit_uint(cfg_dict['ov_limit_mV'])
        builder.add_16bit_uint(cfg_dict['uv_limit_mV'])
        builder.add_16bit_uint(cfg_dict['oc_thresh_adc'])
        builder.add_16bit_uint(cfg_dict['oc_retry'])
        builder.add_16bit_uint(cfg_dict['oc_cooldown_ms'])
        builder.add_32bit_uint(cfg_dict['healthy_state_ms']) # 32-bit

        payload = builder.to_registers()
        return self._write_multiple(0, payload)   

    
    def _reconnect(self):
        try:
            self.client.close()
            time.sleep(0.2)
            self.client.connect()
        except:
            pass

    def get_influx_point(self):
        if not self.last_data:
            return None

        d = self.last_data
        p = Point("bms_measurement").tag("bms_id", str(self.slave_id))
        
        p.field("current_a", d["current_a"])
        p.field("soc_percentage", d["soc"])
        
        for i, voltage in enumerate(d["cells"]):
            p.field(f"cell_voltage_{i+1}_v", voltage)
            
        for i, temp in enumerate(d["temps_c"]):
            p.field(f"temp_{i+1}_c", temp)
            
        return p

    def set_bms_mode(self, mode_val):
        """0=Reset, 2=Discharge, 3=Off"""
        return self._write_single(self.REG_MOSFET_CTRL, mode_val)

    def _write_single(self, address, value):
        try:
            if not self.client.connected:
                self.client.connect()
            
            self.client.write_register(address=address, value=value, slave=self.slave_id)
            return True
        except:
            self._reconnect()
            return False
        
    def _write_multiple(self, address, values):
        try:
            if not self.client.connected: self.client.connect()
            self.client.write_registers(address=address, values=values, slave=self.slave_id)
            return True
        except:
            self._reconnect()
            return False