#ifndef __BMS_H__
#define __BMS_H__

#include "gpio.h"
#include "port.h"
#include "utils.h"
#include <stdint.h>

// Generic confgiurations
#define BMS_MAX_CELLS 4
#define BMS_MAX_TEMP_SENSORS 2
#define SLOW_LOOP_INTERVAL_DEFAULT_MS 500

// NTC
#define BETA 3984.0f
#define RESISTOR_SERIES 10000.0f
#define R_NOMINAL 10000.0f
#define T_NOMINAL 298.15f
#define MIN_TEMP -2000
#define MAX_TEMP 4000

// Current Sensing
#define V_IN 3.3f
#define REFERENCE_V 1.65f
#define GAIN 50.0f
#define R_SHUNT 0.003f

// State of Charge
#define OCV_QUIET_CURRENT_DEFAULT_mA 100
#define OCV_REST_TOP_DEFAULT_mV 3400
#define OCV_REST_BOTTOM_DEFAULT_mV 3000
#define BATTERY_CAPACITY_DEFAULT_MAH 2500
#define OCV_SETTLING_TIME_DEFAULT_MS 30000

// Mosfet flags
#define BMS_STATE_RESET 0
#define BMS_STATE_CHARGE 1
#define BMS_STATE_DISCHARGE 2
#define BMS_STATE_OFF 3

// Safety
#define OVERVOLTAGE_LIMIT_DEFAULT_mV 3700
#define UNDERVOLTAGE_LIMIT_DEFAULT_mV 2900
#define OVERTEMPERATURE_LIMIT_DEFAULT_c 80
#define UNDERTEMPERATURE_LIMIT_DEFAULT_c -20
#define OC_THRESHOLD_HIGH_ADC_DEFAULT 3900 // Pure adc value
#define OC_RETRY_COUNT_DEFAULT 3
#define OC_RETRY_COOLDOWN_DEFAULT_MS 2000
#define OC_HEALTHY_STATE_DEFAULT_MS 30000

typedef struct {
  GPIO_TypeDef *port;
  uint32_t pin;
} MuxPin_t;

typedef struct {
  USHORT slow_loop_interval_ms;
  USHORT ocv_quiet_current_mA;
  USHORT ocv_rest_top_mV;
  USHORT ocv_rest_bottom_mV;
  ULONG battery_capacity_mAh;
  USHORT ocv_settling_time_ms;
  USHORT overvoltage_limit_mV;
  USHORT undervoltage_limit_mV;
  USHORT overtemperature_limit_c;
  USHORT undertemperature_limit_c;
  USHORT oc_threshold_high_adc;
  USHORT oc_retry_count;
  USHORT oc_retry_cooldown_ms;
  ULONG oc_healthy_state_ms;
} BMS_config_t;

// Used for storing BMS related variables
// These are not sent anywhere by default
typedef struct {
  // State Variables
  float remaining_capacity_mAh;
  int16_t current_mA;
  uint16_t cell_voltage_mV[BMS_MAX_CELLS];
  int16_t cell_temperature_c[BMS_MAX_TEMP_SENSORS];
  uint32_t last_time_ms;
  uint32_t last_slow_loop_ms;
  uint32_t flags;
  uint8_t oc_retry_count;
  uint32_t fault_start_time_ms;
  uint32_t last_healthy_time_ms;
  uint32_t rest_start_time_ms;
  BMS_config_t conf;
} BMS_handle_t;

// This struct is sent over MODBUS by DEFAULT
// Note that for signed values 2s complement is used
typedef struct __attribute__((packed)) {
  USHORT bms_id;
  USHORT cell_voltage_mV[BMS_MAX_CELLS];
  USHORT current_mA;
  USHORT cell_temperature_x100_c[BMS_MAX_TEMP_SENSORS];
  USHORT soc;
  ULONG flags;
} BMS_output_t;

// This struct is used to receive data from MODBUS
typedef struct __attribute__((packed)) {
  USHORT mosfet_control;
  BMS_config_t conf;
} BMS_input_t;

typedef enum {
  BMS_FLAG_OVERVOLTAGE = (1 << 0),
  BMS_FLAG_UNDERVOLTAGE = (1 << 1),
  BMS_FLAG_OVERCURRENT = (1 << 2),
  BMS_FLAG_OVERTEMP = (1 << 3),
  BMS_FLAG_UNDERTEMP = (1 << 4),
  BMS_FLAG_MODE_CHARGE = (1 << 5),
  BMS_FLAG_MODE_DISCHARGE = (1 << 6),
  BMS_FLAG_MODE_OFF = (1 << 7),
  BMS_FLAG_RESTART_REQUIRED = (1 << 8)
} BMS_flags_t;

void BMS_init(BMS_handle_t *handle);
void BMS_update(BMS_handle_t *handle);

USHORT BMS_get_cell_voltage_mV(BMS_handle_t *handle, uint8_t cell);
USHORT BMS_get_cell_temperature_c(BMS_handle_t *handle, int channel);
USHORT BMS_get_pack_current_mA(BMS_handle_t *handle);
USHORT BMS_get_soc(BMS_handle_t *handle);

void BMS_mode_set_charge(BMS_handle_t *handle);
void BMS_mode_set_discharge(BMS_handle_t *handle);
void BMS_mode_set_off(BMS_handle_t *handle);

void BMS_reset_faults(BMS_handle_t *handle);
void BMS_manage_faults(BMS_handle_t *handle);
uint8_t BMS_overvoltage_protection(BMS_handle_t *handle);
uint8_t BMS_undervoltage_protection(BMS_handle_t *handle);
uint8_t BMS_overtemperature_protection(BMS_handle_t *handle);
uint8_t BMS_undertemperature_protection(BMS_handle_t *handle);

void BMS_copy_conf_from_modbus(BMS_handle_t *handle, BMS_input_t *modbus);
void BMS_copy_conf_to_modbus(BMS_handle_t *handle, BMS_input_t *modbus);

#endif // __BMS_H__