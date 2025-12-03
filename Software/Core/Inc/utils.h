#ifndef __UTILS_H__
#define __UTILS_H__

#include <stdint.h>

#define UTIL_FLAG_SET(reg, mask) ((reg) |= (mask))
#define UTIL_FLAG_CLEAR(reg, mask) ((reg) &= ~(mask))
#define UTIL_FLAG_TOGGLE(reg, mask) ((reg) ^= (mask))
#define UTIL_FLAG_IS_SET(reg, mask) ((reg) & (mask))
#define UTIL_FLAG_CHECK_ALL(reg, mask) (((reg) & (mask)) == (mask))

void util_tick_sys_time();
uint32_t util_get_sys_time();

#endif // __UTILS_H__