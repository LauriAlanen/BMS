#include "bms.h"
#include "stm32l1xx_ll_utils.h"
#include <stdint.h>

const MuxPin_t MUX_PINS[] = {
    {MUX_BIT0_GPIO_Port, First_Bit_Pin}, // Bit 0 (LSB)
    {MUX_BIT1_GPIO_Port, Second_Bit_Pin},
};

USHORT BMS_measure_cell_voltage_mV(uint8_t cell) {
  int num_pins = sizeof(MUX_PINS) / sizeof(MuxPin_t);

  for (int i = 0; i < num_pins; i++) {
    if ((cell >> i) & 0x01) {
      LL_GPIO_SetOutputPin(MUX_PINS[i].port, MUX_PINS[i].pin);
    } else {
      LL_GPIO_ResetOutputPin(MUX_PINS[i].port, MUX_PINS[i].pin);
    }
  }

  LL_mDelay(1);
  LL_ADC_ClearFlag_OVR(ADC1);
  LL_ADC_ClearFlag_EOCS(ADC1);

  LL_ADC_REG_StartConversionSWStart(ADC1);
  while (!LL_ADC_IsActiveFlag_EOCS(ADC1))
    ;

  // Scale to max rating of 4V and return in mV
  uint16_t raw_adc = LL_ADC_REG_ReadConversionData12(ADC1);
  return (USHORT)((raw_adc * 4000) / 4095);
}