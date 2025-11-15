#ifndef __PORT_H
#define __PORT_H

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

#include "cmsis_compiler.h"
#include "cmsis_gcc.h"
#include "stm32l1xx.h"

#include "main.h"

#define INLINE inline
#define PR_BEGIN_EXTERN_C extern "C" {
#define PR_END_EXTERN_C }

#define ENTER_CRITICAL_SECTION() __disable_irq()
#define EXIT_CRITICAL_SECTION() __enable_irq()

#define UNUSED(x) (void)(x)

typedef uint8_t BOOL;
typedef unsigned char UCHAR;
typedef char CHAR;
typedef uint16_t USHORT;
typedef int16_t SHORT;
typedef uint32_t ULONG;
typedef int32_t LONG;

extern volatile USHORT downcounter;

#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif

void modbusInit(void);
void modbusPoll(void);

#endif