#ifndef __BMS_H__
#define __BMS_H__

#include "gpio.h"
#include "port.h"
#include <stdint.h>

#define BMS_MAX_CELLS 4
#define BMS_MAX_TEMP_SENSORS 2

typedef struct {
  GPIO_TypeDef *port;
  uint32_t pin;
} MuxPin_t;

typedef struct __attribute__((packed)) {
  USHORT bms_id;
  USHORT cell_voltage_mV[BMS_MAX_CELLS];
  USHORT current_mA;
  USHORT temperature_x100_c[BMS_MAX_TEMP_SENSORS];
} BMS_output_t;

typedef struct __attribute__((packed)) {
  USHORT mosfet_control; // 0=charge, 1=discharge
} BMS_control_t;

USHORT BMS_measure_cell_voltage_mV(uint8_t cell);

// Prevent adding of padding bytes

#endif // __BMS_H__