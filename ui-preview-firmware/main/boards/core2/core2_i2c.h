#pragma once
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

// Single internal I2C bus on GPIO21/SDA and GPIO22/SCL for all Core2 peripherals.
esp_err_t core2_i2c_init(void);
esp_err_t core2_i2c_read(uint8_t addr, uint8_t reg, uint8_t *buf, size_t len);
esp_err_t core2_i2c_write(uint8_t addr, uint8_t reg, uint8_t value);
