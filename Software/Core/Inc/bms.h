#ifndef __BMS_H__
#define __BMS_H__

#include "gpio.h"
#include "port.h"
#include <stdint.h>

// Generic
#define BMS_MAX_CELLS 4
#define BMS_MAX_TEMP_SENSORS 2

// NTC
#define BETA 3984.0f
#define RESISTOR_SERIES 10000.0f
#define R_NOMINAL 10000.0f
#define T_NOMINAL 298.15f

// Current Sensing
#define V_IN 3.3f
#define REFERENCE_V 1.65f
#define GAIN 50.0f
#define R_SHUNT 0.003f

// State of Charge
#define BATTERY_CAPACITY_MAH 2500
#define OCV_ZERO_LIMIT_TOP_mV 3500
#define OCV_ZERO_LIMIT_BOTTOM_mV 2900

typedef struct {
  GPIO_TypeDef *port;
  uint32_t pin;
} MuxPin_t;

// Used for storing BMS related variables
// These are not sent anywhere by default
typedef struct {
  float remaining_capacity_mAh;
  uint32_t last_time_ms;
} BMS_handle_t;

// Prevent adding of padding bytes
// This struct is sent over MODBUS by DEFAULT
typedef struct __attribute__((packed)) {
  USHORT bms_id;
  USHORT cell_voltage_mV[BMS_MAX_CELLS];
  USHORT current_mA;
  USHORT temperature_x100_c[BMS_MAX_TEMP_SENSORS];
  USHORT soc;
} BMS_output_t;

// Prevent adding of padding bytes
typedef struct __attribute__((packed)) {
  USHORT mosfet_control; // 0=charge, 1=discharge
} BMS_control_t;

USHORT BMS_measure_cell_voltage_mV(uint8_t cell);
USHORT BMS_read_cell_temperature_c(int channel);
USHORT BMS_read_pack_current_mA(BMS_handle_t *handle);
USHORT BMS_get_soc(BMS_handle_t *handle);
void BMS_init(BMS_handle_t *handle);

#endif // __BMS_H__