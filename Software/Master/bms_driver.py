import time
from influxdb_client import Point

class BMS:
    # --- Write Register Map ---
    REG_MOSFET_CTRL = 0
    REG_OV_LIMIT    = 1
    REG_UV_LIMIT    = 2
    
    # --- Configuration ---
    # Total read registers (ID + 4 Cells + Current + 2 Temps + SoC)
    READ_LEN = 1 + 4 + 1 + 2 + 1 
    MAX_CELLS = 4
    MAX_TEMPS = 2

    def __init__(self, client, slave_id):
        self.client = client
        self.slave_id = slave_id
        self.last_data = {}

    def _to_signed(self, val):
        return val if val < 0x8000 else val - 0x10000

    def fetch_data(self, st=None):
        data = self._read()
        if data:
            self.last_data = data
            return data

        self._reconnect()
        data = self._read()
        
        if data:
            self.last_data = data
            return data
            
        return None

    def _read(self):
        try:
            if not self.client.connected:
                self.client.connect()

            rr = self.client.read_input_registers(address=0, count=self.READ_LEN, device_id=self.slave_id)
            if rr.isError():
                return None
            
            regs = rr.registers
            
            data = {
                "id": regs[0],
                "cells": [regs[1 + i]/1000.0 for i in range(self.MAX_CELLS)],
                "current_a": self._to_signed(regs[5]) / 1000.0,
                "temps_c": [self._to_signed(regs[6 + i])/100.0 for i in range(self.MAX_TEMPS)],
                "soc": regs[8] / 100.0
            }
            
            data["pack_voltage"] = sum(data["cells"])
            data["max_cell_v"] = max(data["cells"])
            data["min_cell_v"] = min(data["cells"])
            
            return data
        except Exception:
            return None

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

    def set_mosfet_mode(self, mode_val):
        """0=Reset, 2=Discharge, 3=Off"""
        return self._write(self.REG_MOSFET_CTRL, mode_val)

    def set_ov_limit(self, limit_mV):
        return self._write(self.REG_OV_LIMIT, int(limit_mV))

    def set_uv_limit(self, limit_mV):
        return self._write(self.REG_UV_LIMIT, int(limit_mV))

    def _write(self, address, value):
        try:
            if not self.client.connected:
                self.client.connect()
            
            self.client.write_register(address=address, value=value, device_id=self.slave_id, no_response_expected=True)
            return True
        except:
            self._reconnect()
            return False