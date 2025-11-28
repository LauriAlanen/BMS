#ifndef __PORT_INTERNAL_H
#define __PORT_INTERNAL_H

#include "main.h"
#include "port.h"

#define DE_PORT RS485_DE_GPIO_Port
#define DE_PIN RS485_DE_Pin
#define MB_USART USART1
#define MB_IRQn USART1_IRQn

#define RS485_TX_ENABLE() LL_GPIO_SetOutputPin(DE_PORT, DE_PIN)
#define RS485_RX_ENABLE() LL_GPIO_ResetOutputPin(DE_PORT, DE_PIN)

/* define default USART IRQ priority and subpriority if not defined */
#ifndef MB_USART_IRQ_priority
#define MB_USART_IRQ_priority 3
#endif
#ifndef MB_USART_IRQ_subpriority
#define MB_USART_IRQ_subpriority 1
#endif

/* define default TIM7 IRQ priority and subpriority if not defined */
#ifndef MB_TIM7_IRQ_priority
#define MB_TIM7_IRQ_priority 4
#endif
#ifndef MB_TIM7_IRQ_subpriority
#define MB_TIM7_IRQ_subpriority 1
#endif

#define MB_USART_NR 1

#define MB_USART USART1
#define MB_USART_IRQn USART1_IRQn
#define MB_USART_IRQHandler USART1_IRQHandler
#define MB_USART_CLK_ENABLE()                                                  \
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_USART1)
#define MB_USART_CLK_DISABLE()                                                 \
  LL_APB2_GRP1_DisableClock(LL_APB2_GRP1_PERIPH_USART1)
#define MB_TX_GPIO_CLK_ENABLE()                                                \
  LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA)
#define MB_TX_GPIO_CLK_DISABLE()                                               \
  LL_AHB1_GRP1_DisableClock(LL_AHB1_GRP1_PERIPH_GPIOA)
#define MB_TX_AF LL_GPIO_AF_7
#define MB_RX_GPIO_CLK_ENABLE()                                                \
  LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA)
#define MB_RX_GPIO_CLK_DISABLE()                                               \
  LL_AHB1_GRP1_DisableClock(LL_AHB1_GRP1_PERIPH_GPIOA)
#define MB_RX_AF LL_GPIO_AF_7

#define MB_TIMER_DEBUG 1
#define MB_TIMER_DEBUG_PORT TIM_DEBUG_GPIO_Port
#define MB_TIMER_DEBUG_PIN                                                     \
  TIM_DEBUG_Pin // PA5 is connected to the onboard LED on most Nucleo boards

/* Debug helper functions */
#if MB_TIMER_DEBUG == 1
static inline void vMBTimerDebugSetHigh(void) {
  LL_GPIO_SetOutputPin(MB_TIMER_DEBUG_PORT, MB_TIMER_DEBUG_PIN);
}

static inline void vMBTimerDebugSetLow(void) {
  LL_GPIO_ResetOutputPin(MB_TIMER_DEBUG_PORT, MB_TIMER_DEBUG_PIN);
}
#else
#define vMBTimerDebugSetHigh()
#define vMBTimerDebugSetLow()
#endif

void MB_Uart_Init(void);

#endif // _PORT_INTERNAL_H