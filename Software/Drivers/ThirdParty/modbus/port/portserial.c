#include "mb.h"
#include "mbport.h"
#include "port_internal.h"
#include "usart.h"

LL_USART_InitTypeDef uart_mb;

BOOL xMBPortSerialInit(UCHAR ucPORT, ULONG ulBaudRate, UCHAR ucDataBits,
                       eMBParity eParity) {
  UNUSED(ucPORT);
  UNUSED(ucDataBits);

  LL_USART_InitTypeDef USART_InitStruct = {0};
  LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_USART1);
  LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);

  GPIO_InitStruct.Pin = LL_GPIO_PIN_9;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
  GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
  GPIO_InitStruct.Alternate = LL_GPIO_AF_7;
  LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = LL_GPIO_PIN_10;
  LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  if (eParity == MB_PAR_NONE) {
    USART_InitStruct.DataWidth = LL_USART_DATAWIDTH_8B;
    USART_InitStruct.Parity = LL_USART_PARITY_NONE;
  } else {
    USART_InitStruct.DataWidth = LL_USART_DATAWIDTH_9B;
    USART_InitStruct.Parity =
        (eParity == MB_PAR_ODD) ? LL_USART_PARITY_ODD : LL_USART_PARITY_EVEN;
  }

  USART_InitStruct.BaudRate = ulBaudRate;
  USART_InitStruct.DataWidth = LL_USART_DATAWIDTH_8B;
  USART_InitStruct.StopBits = LL_USART_STOPBITS_1;
  USART_InitStruct.TransferDirection = LL_USART_DIRECTION_TX_RX;
  USART_InitStruct.HardwareFlowControl = LL_USART_HWCONTROL_NONE;
  USART_InitStruct.OverSampling = LL_USART_OVERSAMPLING_16;

  LL_USART_Init(USART1, &USART_InitStruct);
  LL_USART_ConfigAsyncMode(USART1);
  LL_USART_Enable(USART1);

  LL_USART_DisableIT_TXE(USART1);
  LL_USART_DisableIT_RXNE(USART1);

  NVIC_SetPriority(USART1_IRQn,
                   NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 0, 0));
  NVIC_EnableIRQ(USART1_IRQn);

  return TRUE;
}

void MB_Uart_Init(void) {
  // Enable UART peripheral clock
  MB_USART_CLK_ENABLE();

  // Enable GPIO clocks
  MB_TX_GPIO_CLK_ENABLE();
  MB_RX_GPIO_CLK_ENABLE();

  // Configure NVIC for UART interrupt
  NVIC_SetPriority(MB_USART_IRQn,
                   NVIC_EncodePriority(NVIC_GetPriorityGrouping(),
                                       MB_USART_IRQ_priority,
                                       MB_USART_IRQ_subpriority));
  NVIC_DisableIRQ(MB_USART_IRQn);
}

void vMBPortSerialEnable(BOOL rxEnable, BOOL txEnable) {
  // Disable interrupts during configuration
  NVIC_DisableIRQ(MB_USART_IRQn);

  // Configure transmit interrupt
  if (txEnable) {
    RS485_TX_ENABLE();
    LL_USART_EnableIT_TXE(MB_USART);
  } else {
    LL_USART_DisableIT_TXE(MB_USART);

    // Hold the line until we have sent last byte
    if (LL_GPIO_IsOutputPinSet(DE_PORT, DE_PIN)) {
      LL_USART_ClearFlag_TC(MB_USART);
      LL_USART_EnableIT_TC(MB_USART);
    }
  }

  // Configure receive interrupt
  if (rxEnable) {
    LL_USART_EnableIT_RXNE(MB_USART);
    if (!LL_USART_IsEnabledIT_TC(MB_USART)) {
      RS485_RX_ENABLE();
    }
  } else {
    LL_USART_DisableIT_RXNE(MB_USART);
  }

  NVIC_EnableIRQ(MB_USART_IRQn);
}

BOOL xMBPortSerialPutByte(CHAR byte) {
  LL_USART_TransmitData8(MB_USART, (uint8_t)byte);
  return TRUE;
}

BOOL xMBPortSerialGetByte(CHAR *byte) {
  *byte = (CHAR)LL_USART_ReceiveData8(MB_USART);
  return TRUE;
}