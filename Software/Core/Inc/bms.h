#ifndef __BMS_H__
#define __BMS_H__

#include "gpio.h"

typedef struct {
  GPIO_TypeDef *port;
  uint32_t pin;
} MuxPin_t;

float BMS_measure_cell_voltage(uint8_t cell);

#endif // __BMS_H__