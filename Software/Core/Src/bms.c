#include "bms.h"
#include "stm32l1xx_ll_utils.h"
#include <math.h>
#include <stdint.h>

const MuxPin_t MUX_PINS[] = {
    {MUX_BIT0_GPIO_Port, First_Bit_Pin}, // Bit 0 (LSB)
    {MUX_BIT1_GPIO_Port, Second_Bit_Pin},
};

// Private functions
float pBMS_calculate_temp(uint16_t result);
float pBMS_calculate_current(uint16_t result);

USHORT BMS_measure_cell_voltage_mV(uint8_t cell) {
  int num_pins = sizeof(MUX_PINS) / sizeof(MuxPin_t);

  for (int i = 0; i < num_pins; i++) {
    if ((cell >> i) & 0x01) {
      LL_GPIO_SetOutputPin(MUX_PINS[i].port, MUX_PINS[i].pin);
    } else {
      LL_GPIO_ResetOutputPin(MUX_PINS[i].port, MUX_PINS[i].pin);
    }
  }

  LL_ADC_REG_SetSequencerRanks(ADC1, LL_ADC_REG_RANK_1, LL_ADC_CHANNEL_1);

  LL_ADC_ClearFlag_OVR(ADC1);
  LL_ADC_ClearFlag_EOCS(ADC1);

  LL_ADC_REG_StartConversionSWStart(ADC1);
  while (!LL_ADC_IsActiveFlag_EOCS(ADC1))
    ;

  // Scale to max rating of 4V and return in mV
  uint16_t raw_adc = LL_ADC_REG_ReadConversionData12(ADC1);
  return (USHORT)((raw_adc * 4000) / 4095);
}

// Someone did this on arduino so tried this (Steinhart-Hart equation
// simplified)
float pBMS_calculate_temp(uint16_t result) {
  float NTC_Resistance = RESISTOR_SERIES / ((4095.0f / (float)result) - 1.0f);
  float log_value = logf(NTC_Resistance / R_NOMINAL);
  float temperature_kelvin = 1.0f / ((1.0f / T_NOMINAL) + (log_value / BETA));

  return temperature_kelvin - 273.15f;
}

USHORT BMS_read_cell_temperature_c(int channel) {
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
  uint16_t result = LL_ADC_REG_ReadConversionData12(ADC1);

  float temperature = pBMS_calculate_temp(result);

  return (USHORT)temperature * 100; // Return the float temperature
}

float pBMS_calculate_current(uint16_t result) {
  float V_out = ((float)result / 4095.0f) * V_IN;
  float V_shunt = (V_out - REFERENCE_V) / GAIN;
  float Current = V_shunt / R_SHUNT;

  return Current;
}

USHORT BMS_read_pack_current_mA(void) {
  LL_ADC_REG_SetSequencerRanks(ADC1, LL_ADC_REG_RANK_1, LL_ADC_CHANNEL_15);
  LL_ADC_REG_StartConversionSWStart(ADC1);
  while (!LL_ADC_IsActiveFlag_EOCS(ADC1))
    ;
  uint16_t result = LL_ADC_REG_ReadConversionData12(ADC1);

  float current_amperes = pBMS_calculate_current(result);
  USHORT current_mA = (USHORT)(current_amperes * 1000.0f);

  return current_mA;
}