#ifndef __MODBUS_H__
#define __MODBUS_H__

#include "bms.h"
#include "main.h"
#include "mb.h"
#include "mbport.h"
#include "port_internal.h"

#define REG_HOLDING_START 1
#define REG_HOLDING_NREGS (sizeof(BMS_control_t) / sizeof(USHORT))

#define REG_INPUT_START 1
#define REG_INPUT_NREGS (sizeof(BMS_output_t) / sizeof(USHORT))

#define SLAVE_ID 0x01
#define MB_BAUDRATE 9600

eMBErrorCode eMBRegInputCB(UCHAR *pucRegBuffer, USHORT usAddress,
                           USHORT usNRegs);
eMBErrorCode eMBRegHoldingCB(UCHAR *pucRegBuffer, USHORT usAddress,
                             USHORT usNRegs, eMBRegisterMode eMode);
eMBErrorCode eMBRegCoilsCB(UCHAR *pucRegBuffer, USHORT usAddress,
                           USHORT usNCoils, eMBRegisterMode eMode);
eMBErrorCode eMBRegDiscreteCB(UCHAR *pucRegBuffer, USHORT usAddress,
                              USHORT usNDiscrete);

void MODBUS_init(void);
void MODBUS_set_output_buffer(BMS_output_t *pData);

#endif // __MODBUS_H__