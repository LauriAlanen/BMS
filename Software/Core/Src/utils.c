#include "utils.h"
#include "main.h"
#include <stdint.h>

__IO uint32_t system_time = 0;

inline void util_tick_sys_time() { system_time++; }
inline uint32_t util_get_sys_time() { return system_time; }