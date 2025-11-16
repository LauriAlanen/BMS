#ifndef __BMS_H__
#define __BMS_H__

#include "gpio.h"
#include "port.h"
#include <stdint.h>

#define BMS_MAX_CELLS 4
#define BMS_MAX_TEMP_SENSORS 2

// NTC Constants
#define BETA 3984.0f
#define RESISTOR_SERIES 10000.0f
#define R_NOMINAL 10000.0f
#define T_NOMINAL 298.15f

#define V_IN 3.3f
#define REFERENCE_V 1.65f
#define GAIN 50.0f
#define R_SHUNT 0.003f

typedef struct {
  GPIO_TypeDef *port;
  uint32_t pin;
} MuxPin_t;

// Prevent adding of padding bytes
typedef struct __attribute__((packed)) {
  USHORT bms_id;
  USHORT cell_voltage_mV[BMS_MAX_CELLS];
  USHORT current_mA;
  USHORT temperature_x100_c[BMS_MAX_TEMP_SENSORS];
} BMS_output_t;

// Prevent adding of padding bytes
typedef struct __attribute__((packed)) {
  USHORT mosfet_control; // 0=charge, 1=discharge
} BMS_control_t;

USHORT BMS_measure_cell_voltage_mV(uint8_t cell);
USHORT BMS_read_cell_temperature_c(int channel);
USHORT BMS_read_pack_current_mA(void);

#endif // __BMS_H__