#include "modbus.h"
#include "mb.h"
#include "stm32l1xx_ll_utils.h"
#include "string.h"
#include "usart.h"
#include "utils.h"
#include <stdio.h>

void Error_Handler(void);

static USHORT usRegHoldingBuf[REG_HOLDING_NREGS] = {0};
static USHORT usRegInputBuf[REG_INPUT_NREGS] = {0};
BMS_control_t *MODBUS_in = (BMS_control_t *)&usRegHoldingBuf[0];

void MODBUS_init(void) {
  eMBErrorCode eStatus;

  UART_Send_String(USART2, "Initializing MODBUS RTU\r\n");
  eStatus = eMBInit(MB_RTU, SLAVE_ID, 0, MB_BAUDRATE, MB_PAR_NONE);
  eStatus = eMBEnable();

  if (eStatus != MB_ENOERR) {
    Error_Handler();
  }
}

void MODBUS_set_output_buffer(BMS_output_t *pData) {
  memcpy(usRegInputBuf, pData, sizeof(BMS_output_t));
}

eMBErrorCode eMBRegInputCB(UCHAR *pucRegBuffer, USHORT usAddress,
                           USHORT usNRegs) {
  eMBErrorCode eStatus = MB_ENOERR;
  int iRegIndex;

  if ((usAddress >= REG_INPUT_START) &&
      (usAddress + usNRegs <= REG_INPUT_START + REG_INPUT_NREGS)) {

    iRegIndex = (int)(usAddress - REG_INPUT_START);

    while (usNRegs > 0) {
      *pucRegBuffer++ = (unsigned char)(usRegInputBuf[iRegIndex] >> 8);
      *pucRegBuffer++ = (unsigned char)(usRegInputBuf[iRegIndex] & 0xFF);
      iRegIndex++;
      usNRegs--;
    }
  } else {
    eStatus = MB_ENOREG;
  }

  return eStatus;
}

// Not in use at the moment, but might be needed later
eMBErrorCode eMBRegHoldingCB(UCHAR *pucRegBuffer, USHORT usAddress,
                             USHORT usNRegs, eMBRegisterMode eMode) {
  eMBErrorCode eStatus = MB_ENOERR;
  int iRegIndex;

  if ((usAddress >= REG_HOLDING_START) &&
      (usAddress + usNRegs <= REG_HOLDING_START + REG_HOLDING_NREGS)) {

    iRegIndex = (int)(usAddress - REG_HOLDING_START);

    switch (eMode) {
    // Master is READING (Function Code 03)
    case MB_REG_READ:
      while (usNRegs > 0) {
        *pucRegBuffer++ = (unsigned char)(usRegHoldingBuf[iRegIndex] >> 8);
        *pucRegBuffer++ = (unsigned char)(usRegHoldingBuf[iRegIndex] & 0xFF);
        iRegIndex++;
        usNRegs--;
      }
      break;

    // Master is WRITING (Function Code 06, 16)
    case MB_REG_WRITE:
      while (usNRegs > 0) {
        usRegHoldingBuf[iRegIndex] = *pucRegBuffer++ << 8;
        usRegHoldingBuf[iRegIndex] |= *pucRegBuffer++;
        iRegIndex++;
        usNRegs--;
      }
      break;
    }

  } else {
    eStatus = MB_ENOREG;
  }

  return eStatus;
}

eMBErrorCode eMBRegCoilsCB(UCHAR *pucRegBuffer, USHORT usAddress,
                           USHORT usNCoils, eMBRegisterMode eMode) {
  UNUSED(pucRegBuffer);
  UNUSED(usAddress);
  UNUSED(usNCoils);
  UNUSED(eMode);

  return MB_ENOREG;
}

eMBErrorCode eMBRegDiscreteCB(UCHAR *pucRegBuffer, USHORT usAddress,
                              USHORT usNDiscrete) {
  UNUSED(pucRegBuffer);
  UNUSED(usAddress);
  UNUSED(usNDiscrete);

  return MB_ENOREG;
}