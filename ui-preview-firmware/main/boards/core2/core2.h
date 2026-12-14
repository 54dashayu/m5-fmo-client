#pragma once
#include <stdint.h>
// Core2 board scaffolding. Real implementations land in P2/P4/P6.
void core2_power_init(void);
void core2_touch_init(void);
uint8_t core2_touch_mask(void);
