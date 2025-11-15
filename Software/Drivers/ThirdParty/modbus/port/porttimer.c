#include "mb.h"
#include "mbport.h"
#include "port_internal.h"

static USHORT timeout = 0;
volatile USHORT downcounter = 0;

// TIM7 uses HSI 16
BOOL xMBPortTimersInit(USHORT usTim1Timerout50us) {
  LL_TIM_InitTypeDef TIM_InitStruct = {0};
  LL_RCC_ClocksTypeDef RCC_Clocks = {0};

  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM7);
  LL_RCC_GetSystemClocksFreq(&RCC_Clocks);

  uint32_t tim_clk = RCC_Clocks.PCLK1_Frequency;
  // APB timer clock quirk, tim_clk is 2x PCLK1_Frequency if prescaler is not 1
  if (RCC_Clocks.PCLK1_Frequency != RCC_Clocks.HCLK_Frequency) {
    tim_clk *= 2; //
  }

  // Calculate 1 µs tick
  uint32_t prescaler_val = (tim_clk / 1000000) - 1;
  TIM_InitStruct.Prescaler = prescaler_val;
  TIM_InitStruct.CounterMode = LL_TIM_COUNTERMODE_UP;
  TIM_InitStruct.Autoreload = 50 - 1; // ISR every 50µs
  LL_TIM_Init(TIM7, &TIM_InitStruct);

  LL_TIM_DisableARRPreload(TIM7);
  LL_TIM_SetTriggerOutput(TIM7, LL_TIM_TRGO_UPDATE);
  LL_TIM_DisableMasterSlaveMode(TIM7);

  timeout = usTim1Timerout50us;

  NVIC_SetPriority(TIM7_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(),
                                                  MB_TIM7_IRQ_priority,
                                                  MB_TIM7_IRQ_subpriority));

  return TRUE;
}

void vMBPortTimersEnable(void) {
  downcounter = timeout;

  vMBTimerDebugSetHigh();

  LL_TIM_EnableIT_UPDATE(TIM7);
  LL_TIM_EnableCounter(TIM7);

  NVIC_EnableIRQ(TIM7_IRQn);
}

void vMBPortTimersDisable(void) {
  LL_TIM_DisableCounter(TIM7);
  LL_TIM_DisableIT_UPDATE(TIM7);
  NVIC_DisableIRQ(TIM7_IRQn);

  vMBTimerDebugSetLow();
}