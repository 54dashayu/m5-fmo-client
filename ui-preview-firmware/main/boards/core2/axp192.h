#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#define AXP192_ADDR 0x34

esp_err_t axp192_init(void);
esp_err_t axp192_read(uint8_t reg, uint8_t *buf, size_t len);
esp_err_t axp192_write(uint8_t reg, uint8_t value);
void axp192_set_speaker(bool enabled);
void axp192_set_lcd_reset(bool high);
void axp192_set_backlight(int percent);
int axp192_battery_percent(bool *charging);
