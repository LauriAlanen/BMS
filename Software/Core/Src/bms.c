#include "bms.h"
#include "main.h"
#include "stm32l1xx_ll_utils.h"
#include "utils.h"
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

const MuxPin_t MUX_PINS[] = {
    {MUX_BIT0_GPIO_Port, MUX_BIT0_Pin}, // Bit 0 (LSB)
    {MUX_BIT1_GPIO_Port, MUX_BIT1_Pin},
};

// Private functions
static uint16_t pBMS_hw_read_current_adc(void);
static uint16_t pBMS_hw_read_voltage_adc(uint8_t cell_idx);
static uint16_t pBMS_hw_read_temp_adc(uint8_t channel);
static void pBMS_update_coulomb_counter(BMS_handle_t *handle);
static void pBMS_try_ocv_recalibration(BMS_handle_t *handle);
static void pBMS_try_overcurrrent_recovery(BMS_handle_t *handle);
static uint16_t pBMS_calc_voltage_from_adc(uint16_t raw_voltage);
static float pBMS_calc_current_from_adc(uint16_t raw_current);
static float pBMS_calc_temp_from_adc(uint16_t raw_temperature);

// Core functions
void BMS_init(BMS_handle_t *handle) {
  memset(handle, 0, sizeof(BMS_handle_t));
  handle->last_time_ms = util_get_sys_time();
  handle->last_slow_loop_ms = util_get_sys_time();
  // Set initially to 50%
  handle->remaining_capacity_mAh = BATTERY_CAPACITY_DEFAULT_MAH / 2.0f;

  // Set configs to default values
  handle->conf.slow_loop_interval_ms = SLOW_LOOP_INTERVAL_DEFAULT_MS;
  handle->conf.ocv_quiet_current_mA = OCV_QUIET_CURRENT_DEFAULT_mA;
  handle->conf.ocv_rest_top_mV = OCV_REST_TOP_DEFAULT_mV;
  handle->conf.ocv_rest_bottom_mV = OCV_REST_BOTTOM_DEFAULT_mV;
  handle->conf.battery_capacity_mAh = BATTERY_CAPACITY_DEFAULT_MAH;
  handle->conf.ocv_settling_time_ms = OCV_SETTLING_TIME_DEFAULT_MS;
  handle->conf.overvoltage_limit_mV = OVERVOLTAGE_LIMIT_DEFAULT_mV;
  handle->conf.undervoltage_limit_mV = UNDERVOLTAGE_LIMIT_DEFAULT_mV;
  handle->conf.overtemperature_limit_c = OVERTEMPERATURE_LIMIT_DEFAULT_c;
  handle->conf.undertemperature_limit_c = UNDERTEMPERATURE_LIMIT_DEFAULT_c;
  handle->conf.oc_threshold_high_adc = OC_THRESHOLD_HIGH_ADC_DEFAULT;
  handle->conf.oc_retry_count = OC_RETRY_COUNT_DEFAULT;
  handle->conf.oc_retry_cooldown_ms = OC_RETRY_COOLDOWN_DEFAULT_MS;
  handle->conf.oc_healthy_state_ms = OC_HEALTHY_STATE_DEFAULT_MS;
}

// Note that this runs two different loops
// Fast loop, time critical soc calculation and current sensing
// Slow loop, voltage, temperature sensing and "slow" protections
void BMS_update(BMS_handle_t *handle) {
  uint32_t now = util_get_sys_time();

  uint16_t raw_current = pBMS_hw_read_current_adc();
  float current = pBMS_calc_current_from_adc(raw_current);

  handle->current_mA = (int16_t)(current * 1000.0f);

  pBMS_update_coulomb_counter(handle);

  // Slow loop start
  if ((now - handle->last_slow_loop_ms) >= handle->conf.slow_loop_interval_ms) {
    handle->last_slow_loop_ms = now;

    for (int i = 0; i < BMS_MAX_CELLS; i++) {
      uint16_t raw_voltage = pBMS_hw_read_voltage_adc(i);
      handle->cell_voltage_mV[i] = pBMS_calc_voltage_from_adc(raw_voltage);
    }

    for (int i = 0; i < BMS_MAX_TEMP_SENSORS; i++) {
      uint16_t raw_temperature = pBMS_hw_read_temp_adc(i);
      float temperature_c = pBMS_calc_temp_from_adc(raw_temperature);
      handle->cell_temperature_c[i] = (int16_t)(temperature_c * 100.0f);
    }

    // Yes all of these could be optimzed into one loop but this is more
    // readable
    if (BMS_overvoltage_protection(handle)) {
      UTIL_FLAG_SET(handle->flags, BMS_FLAG_OVERVOLTAGE);
      BMS_mode_set_off(handle);
    }

    if (BMS_undervoltage_protection(handle)) {
      UTIL_FLAG_SET(handle->flags, BMS_FLAG_UNDERVOLTAGE);
      BMS_mode_set_off(handle);
    }

    if (BMS_overtemperature_protection(handle)) {
      UTIL_FLAG_SET(handle->flags, BMS_FLAG_OVERTEMP);
      BMS_mode_set_off(handle);
    }

    if (BMS_undertemperature_protection(handle)) {
      UTIL_FLAG_SET(handle->flags, BMS_FLAG_UNDERTEMP);
      BMS_mode_set_off(handle);
    }
  }

  pBMS_try_ocv_recalibration(handle);
}

// Getters, read from "cache"
USHORT BMS_get_cell_voltage_mV(BMS_handle_t *handle, uint8_t cell_index) {
  if (cell_index >= BMS_MAX_CELLS)
    return 0;
  return handle->cell_voltage_mV[cell_index];
}

USHORT BMS_get_pack_current_mA(BMS_handle_t *handle) {
  return (USHORT)handle->current_mA;
}

USHORT BMS_get_cell_temperature_c(BMS_handle_t *handle, int channel) {
  if (channel >= BMS_MAX_TEMP_SENSORS)
    return 0;
  return (USHORT)handle->cell_temperature_c[channel];
}

USHORT BMS_get_soc(BMS_handle_t *handle) {
  float soc = (handle->remaining_capacity_mAh /
               (float)handle->conf.battery_capacity_mAh) *
              100.0f;
  return (USHORT)(soc * 100.0f);
}

// Private helpers
static uint16_t pBMS_hw_read_voltage_adc(uint8_t cell) {
  int num_pins = sizeof(MUX_PINS) / sizeof(MuxPin_t);
  for (int i = 0; i < num_pins; i++) {
    if ((cell >> i) & 0x01)
      LL_GPIO_SetOutputPin(MUX_PINS[i].port, MUX_PINS[i].pin);
    else
      LL_GPIO_ResetOutputPin(MUX_PINS[i].port, MUX_PINS[i].pin);
  }

  LL_mDelay(1); // Mux settling time

  LL_ADC_REG_SetSequencerRanks(ADC1, LL_ADC_REG_RANK_1, LL_ADC_CHANNEL_1);
  LL_ADC_ClearFlag_OVR(ADC1);
  LL_ADC_ClearFlag_EOCS(ADC1);
  LL_ADC_REG_StartConversionSWStart(ADC1);
  while (!LL_ADC_IsActiveFlag_EOCS(ADC1))
    ;
  return LL_ADC_REG_ReadConversionData12(ADC1);
}

static uint16_t pBMS_hw_read_current_adc(void) {
  LL_ADC_REG_SetSequencerRanks(ADC1, LL_ADC_REG_RANK_1, LL_ADC_CHANNEL_15);
  LL_ADC_REG_StartConversionSWStart(ADC1);
  while (!LL_ADC_IsActiveFlag_EOCS(ADC1))
    ;
  return LL_ADC_REG_ReadConversionData12(ADC1);
}

static uint16_t pBMS_hw_read_temp_adc(uint8_t channel) {
  uint32_t ADC_CHANNEL;

  if (channel == 0) {
    ADC_CHANNEL = LL_ADC_CHANNEL_14;
  }

  else if (channel == 1) {
    ADC_CHANNEL = LL_ADC_CHANNEL_19;
  }

  else {
    return -1;
  }

  LL_ADC_REG_SetSequencerRanks(ADC1, LL_ADC_REG_RANK_1, ADC_CHANNEL);
  LL_ADC_REG_StartConversionSWStart(ADC1);
  while (!LL_ADC_IsActiveFlag_EOCS(ADC1))
    ;
  return LL_ADC_REG_ReadConversionData12(ADC1);
}

static uint16_t pBMS_calc_voltage_from_adc(uint16_t raw_voltage) {
  // Scale to max rating of 4V (4000mV)
  return (uint16_t)((raw_voltage * 4000) / 4095);
}

static float pBMS_calc_current_from_adc(uint16_t raw_current) {
  float V_out = ((float)raw_current / 4095.0f) * V_IN;
  float V_shunt = (V_out - REFERENCE_V) / GAIN;

  return V_shunt / R_SHUNT;
}

// Someone did this on arduino so tried this (Steinhart-Hart equation
// simplified)
static float pBMS_calc_temp_from_adc(uint16_t raw_temperature) {
  if (raw_temperature == 0)
    return -999.0f;

  float NTC_Resistance =
      RESISTOR_SERIES / ((4095.0f / (float)raw_temperature) - 1.0f);
  float log_value = logf(NTC_Resistance / R_NOMINAL);
  float temperature_kelvin = 1.0f / ((1.0f / T_NOMINAL) + (log_value / BETA));

  return temperature_kelvin - 273.15f;
}

static void pBMS_update_coulomb_counter(BMS_handle_t *handle) {
  uint32_t now = util_get_sys_time();
  uint32_t dt_ms = now - handle->last_time_ms;

  if (dt_ms == 0)
    return;

  handle->last_time_ms = now;
  float dt_hours = (float)dt_ms / 3600000.0f;

  float charge_step_mAh = (float)handle->current_mA * dt_hours; // Q=It
  handle->remaining_capacity_mAh -=
      charge_step_mAh; // Chargestep positive on discharge, negative on charge

  // Clamping, not the ideal case but might happen due to inaccuracy
  if (handle->remaining_capacity_mAh > (float)handle->conf.battery_capacity_mAh)
    handle->remaining_capacity_mAh = (float)handle->conf.battery_capacity_mAh;
  if (handle->remaining_capacity_mAh < 0.0f)
    handle->remaining_capacity_mAh = 0.0f;
}

/* This is still kinda problematic in case one of the cells is extremely
 unbalanced. At the end low cell voltage "wins"
 Also its little bit crude to just jump to 100 or 0 %
*/
static void pBMS_try_ocv_recalibration(BMS_handle_t *handle) {
  uint32_t now = util_get_sys_time();

  // Check if we can try recalibration
  if (abs(handle->current_mA) <= handle->conf.ocv_quiet_current_mA) {
    if (handle->rest_start_time_ms == 0) {
      handle->rest_start_time_ms = now;
    }

    // Wait for battery to settle
    if ((now - handle->rest_start_time_ms) >=
        handle->conf.ocv_settling_time_ms) {

      uint16_t max_cell_mV = 0;
      for (int i = 0; i < BMS_MAX_CELLS; i++) {
        if (BMS_get_cell_voltage_mV(handle, i) > max_cell_mV)
          max_cell_mV = BMS_get_cell_voltage_mV(handle, i);
      }

      if (max_cell_mV >= handle->conf.ocv_rest_top_mV) {
        handle->remaining_capacity_mAh =
            (float)handle->conf.battery_capacity_mAh;
      }

      uint16_t min_cell_mV = 0xFFFF;
      for (int i = 0; i < BMS_MAX_CELLS; i++) {
        if (BMS_get_cell_voltage_mV(handle, i) < min_cell_mV)
          min_cell_mV = BMS_get_cell_voltage_mV(handle, i);
      }

      if (min_cell_mV <= handle->conf.ocv_rest_bottom_mV) {
        handle->remaining_capacity_mAh = 0;
      }
    }
  } else {
    handle->rest_start_time_ms = 0;
  }
}

void pBMS_try_overcurrrent_recovery(BMS_handle_t *handle) {
  uint32_t now = util_get_sys_time();

  if (UTIL_FLAG_IS_SET(handle->flags, BMS_FLAG_OVERCURRENT)) {
    if (handle->oc_retry_count >= handle->conf.oc_retry_count) {
      UTIL_FLAG_SET(handle->flags, BMS_FLAG_RESTART_REQUIRED);
      return; // Issue persists, requires a manual reset
    }

    if (handle->fault_start_time_ms == 0) {
      handle->fault_start_time_ms = now;
    }

    // Clear fault after cooldown
    if ((now - handle->fault_start_time_ms) >=
        handle->conf.oc_retry_cooldown_ms) {
      handle->oc_retry_count++;
      handle->fault_start_time_ms = 0;
      UTIL_FLAG_CLEAR(handle->flags,
                      BMS_FLAG_OVERCURRENT | BMS_FLAG_RESTART_REQUIRED);
    }
  } else {
    // System recovered, reset retry count

    handle->fault_start_time_ms = 0;
  }
}

// Generic BMS functions
void BMS_mode_set_charge(BMS_handle_t *handle) {
  if (UTIL_FLAG_IS_SET(handle->flags, BMS_FLAG_OVERVOLTAGE | BMS_FLAG_OVERTEMP |
                                          BMS_FLAG_UNDERTEMP |
                                          BMS_FLAG_OVERCURRENT)) {
    return;
  }

  UTIL_FLAG_SET(handle->flags, BMS_FLAG_MODE_CHARGE);
  UTIL_FLAG_CLEAR(handle->flags, BMS_FLAG_MODE_DISCHARGE | BMS_FLAG_MODE_OFF);

  LL_GPIO_ResetOutputPin(G_DSG_GPIO_Port, G_DSG_Pin);
  LL_GPIO_SetOutputPin(G_CHG_GPIO_Port, G_CHG_Pin);
  LL_GPIO_SetOutputPin(LED_BUILTIN_GPIO_Port, LED_BUILTIN_Pin);
}

void BMS_mode_set_discharge(BMS_handle_t *handle) {
  if (UTIL_FLAG_IS_SET(handle->flags,
                       BMS_FLAG_UNDERVOLTAGE | BMS_FLAG_OVERVOLTAGE |
                           BMS_FLAG_OVERTEMP | BMS_FLAG_UNDERTEMP |
                           BMS_FLAG_OVERCURRENT)) {
    return;
  }

  UTIL_FLAG_SET(handle->flags, BMS_FLAG_MODE_DISCHARGE);
  UTIL_FLAG_CLEAR(handle->flags, BMS_FLAG_MODE_CHARGE | BMS_FLAG_MODE_OFF);

  LL_GPIO_ResetOutputPin(G_CHG_GPIO_Port, G_CHG_Pin);
  LL_GPIO_SetOutputPin(G_DSG_GPIO_Port, G_DSG_Pin);
  LL_GPIO_SetOutputPin(LED_BUILTIN_GPIO_Port, LED_BUILTIN_Pin);
}

void BMS_mode_set_off(BMS_handle_t *handle) {
  UTIL_FLAG_SET(handle->flags, BMS_FLAG_MODE_OFF);
  UTIL_FLAG_CLEAR(handle->flags,
                  BMS_FLAG_MODE_CHARGE | BMS_FLAG_MODE_DISCHARGE);

  LL_GPIO_ResetOutputPin(G_CHG_GPIO_Port, G_CHG_Pin);
  LL_GPIO_ResetOutputPin(G_DSG_GPIO_Port, G_DSG_Pin);
  LL_GPIO_ResetOutputPin(LED_BUILTIN_GPIO_Port, LED_BUILTIN_Pin);
}

void BMS_reset_faults(BMS_handle_t *handle) {
  handle->oc_retry_count = 0;
  handle->fault_start_time_ms = 0;

  UTIL_FLAG_CLEAR(handle->flags, BMS_FLAG_OVERVOLTAGE | BMS_FLAG_UNDERVOLTAGE |
                                     BMS_FLAG_OVERTEMP | BMS_FLAG_UNDERTEMP |
                                     BMS_FLAG_OVERCURRENT |
                                     BMS_FLAG_RESTART_REQUIRED);
  LL_ADC_ClearFlag_AWD1(ADC1);
}

void BMS_manage_faults(BMS_handle_t *handle) {
  pBMS_try_overcurrrent_recovery(handle);
}

uint8_t BMS_overvoltage_protection(BMS_handle_t *handle) {
  for (int i = 0; i < BMS_MAX_CELLS; i++) {
    uint16_t voltage = BMS_get_cell_voltage_mV(handle, i);

    if (voltage > handle->conf.overvoltage_limit_mV) {
      UTIL_FLAG_SET(handle->flags, BMS_FLAG_OVERVOLTAGE);
      return 1;
    }
  }
  return 0;
}

uint8_t BMS_undervoltage_protection(BMS_handle_t *handle) {
  for (int i = 0; i < BMS_MAX_CELLS; i++) {
    uint16_t voltage = BMS_get_cell_voltage_mV(handle, i);

    if (voltage < handle->conf.undervoltage_limit_mV) {
      UTIL_FLAG_SET(handle->flags, BMS_FLAG_UNDERVOLTAGE);
      return 1;
    }
  }

  return 0;
}

uint8_t BMS_overtemperature_protection(BMS_handle_t *handle) {
  for (int i = 0; i < BMS_MAX_TEMP_SENSORS; i++) {
    int16_t temperature = (int16_t)BMS_get_cell_temperature_c(handle, i);

    if (temperature > handle->conf.overtemperature_limit_c) {
      UTIL_FLAG_SET(handle->flags, BMS_FLAG_OVERTEMP);
      return 1;
    }
  }

  return 0;
}

uint8_t BMS_undertemperature_protection(BMS_handle_t *handle) {
  for (int i = 0; i < BMS_MAX_TEMP_SENSORS; i++) {
    int16_t temperature = (int16_t)BMS_get_cell_temperature_c(handle, i);

    if (temperature < handle->conf.undertemperature_limit_c) {
      UTIL_FLAG_SET(handle->flags, BMS_FLAG_UNDERTEMP);
      return 1;
    }
  }

  return 0;
}

void BMS_copy_conf_from_modbus(BMS_handle_t *handle, BMS_input_t *modbus) {
  memcpy(&handle->conf, &modbus->conf, sizeof(BMS_config_t));

  // This violates the functions purpose, but remains like this for now
  LL_ADC_SetAnalogWDThresholds(ADC1, LL_ADC_AWD_THRESHOLD_HIGH,
                               handle->conf.oc_threshold_high_adc);
}

void BMS_copy_conf_to_modbus(BMS_handle_t *handle, BMS_input_t *modbus_input) {
  memcpy(&modbus_input->conf, &handle->conf, sizeof(BMS_config_t));
}