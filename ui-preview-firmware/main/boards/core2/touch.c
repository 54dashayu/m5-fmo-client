#include "boards/core2/core2.h"
#include "boards/core2/core2_i2c.h"
#include "esp_log.h"
#include "esp_timer.h"
#include <stdint.h>

#define FT6336U_ADDR 0x38
#define TD_STATUS_REG 0x02
#define TOUCH_BUTTON_TOP 200
#define TOUCH_EDGE_MARGIN 20

static const char *TAG = "core2-touch";

void core2_touch_init(void)
{
    esp_err_t err = core2_i2c_init();
    if (err != ESP_OK) ESP_LOGE(TAG, "I2C init failed: %s", esp_err_to_name(err));
}

uint8_t core2_touch_mask(void)
{
    static int64_t last_read_us;
    static uint8_t cached;
    int64_t now = esp_timer_get_time();
    if (now - last_read_us < 20000) return cached;
    last_read_us = now;

    uint8_t data[5] = {0};
    esp_err_t err = core2_i2c_read(FT6336U_ADDR, TD_STATUS_REG, data, sizeof(data));
    if (err != ESP_OK || (data[0] & 0x0F) != 1) { cached = 0; return 0; }

    uint16_t x = (uint16_t)(((data[1] & 0x0F) << 8) | data[2]);
    uint16_t y = (uint16_t)(((data[3] & 0x0F) << 8) | data[4]);
    if (y < TOUCH_BUTTON_TOP || x < TOUCH_EDGE_MARGIN || x > 320 - TOUCH_EDGE_MARGIN) { cached = 0; return 0; }

    cached = x < 106 ? (1 << 0) : (x < 214 ? (1 << 1) : (1 << 2));
    return cached;
}
