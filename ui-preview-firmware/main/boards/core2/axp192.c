#include "boards/core2/axp192.h"
#include "boards/core2/core2_i2c.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <stddef.h>
#include <stdint.h>

static void set_bit(uint8_t reg, uint8_t mask, bool on)
{
    uint8_t value = 0;
    if (axp192_read(reg, &value, 1) != ESP_OK) return;
    uint8_t next = on ? (uint8_t)(value | mask) : (uint8_t)(value & (uint8_t)~mask);
    if (next != value) axp192_write(reg, next);
}

esp_err_t axp192_read(uint8_t reg, uint8_t *buf, size_t len)
{
    return core2_i2c_read(AXP192_ADDR, reg, buf, len);
}

esp_err_t axp192_write(uint8_t reg, uint8_t value)
{
    return core2_i2c_write(AXP192_ADDR, reg, value);
}

void axp192_set_speaker(bool enabled)
{
    // NS4168 SPK_EN hangs on AXP192 GPIO2. 0x92 sets the pin function (bits 2:0,
    // 0 = output) and 0x94 bit2 is its level, 1 = amplifier on -- this is what the
    // factory firmware does via Axp192_SetGPIO2Mode/Level. 0x93 is the GPIO0-2 LDO
    // setting and must not be used here.
    uint8_t mode = 0;
    if (axp192_read(0x92, &mode, 1) == ESP_OK && (mode & 0x07) != 0)
        axp192_write(0x92, (uint8_t)(mode & 0xF8));
    uint8_t state = 0;
    if (axp192_read(0x94, &state, 1) == ESP_OK)
        axp192_write(0x94, (uint8_t)(enabled ? (state | 0x04) : (state & ~0x04)));
    if (esp_log_level_get("axp192") >= ESP_LOG_DEBUG) {
        uint8_t m2 = 0, s2 = 0;
        axp192_read(0x92, &m2, 1);
        axp192_read(0x94, &s2, 1);
        ESP_LOGD("axp192", "speaker %s: 0x92=%02x 0x94=%02x", enabled ? "on" : "off", m2, s2);
    }
}

void axp192_set_lcd_reset(bool high)
{
    // GPIO4 is the LCD/touch reset line. 0x95 sets pin function, 0x96 bit1 drives it.
    uint8_t mode = 0;
    if (axp192_read(0x95, &mode, 1) == ESP_OK) axp192_write(0x95, (uint8_t)((mode & 0xF3) | 0x84));
    set_bit(0x96, 0x02, high);
}

void axp192_set_backlight(int percent)
{
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    if (percent == 0) { set_bit(0x12, 0x02, false); return; }
    int voltage_mv = 1800 + percent * 15; // 1800..3300 mV
    uint8_t value = (uint8_t)((voltage_mv - 700) / 25);
    axp192_write(0x27, value);
    set_bit(0x12, 0x02, true);
}

esp_err_t axp192_init(void)
{
    esp_err_t err = core2_i2c_init();
    if (err != ESP_OK) return err;

    static const uint8_t init[][2] = {
        {0x26, 0x6A}, {0x30, 0x02}, {0x31, 0x04}, {0x32, 0x42},
        {0x33, 0xC0}, {0x35, 0xA2}, {0x36, 0x0C}, {0x40, 0x00},
        {0x41, 0x00}, {0x42, 0x03}, {0x43, 0x00}, {0x44, 0x00},
        {0x82, 0xFF}, {0x83, 0x80}, {0x84, 0x32}, {0x90, 0x07},
        {0x91, 0xA0}, {0x98, 0x00}, {0x99, 0xFF}, {0x9A, 0xFF},
    };
    for (size_t i = 0; i < sizeof(init) / sizeof(init[0]); i++) {
        err = axp192_write(init[i][0], init[i][1]);
        if (err != ESP_OK) return err;
    }

    // LDO2 = 3300 mV (LCD + TF power), LDO3 off (vibration motor unused).
    uint8_t reg28 = 0;
    err = axp192_read(0x28, &reg28, 1);
    if (err != ESP_OK) return err;
    reg28 = (uint8_t)((reg28 & 0x0F) | 0xF0);
    err = axp192_write(0x28, reg28);
    if (err != ESP_OK) return err;
    set_bit(0x12, 0x04, true);
    set_bit(0x12, 0x08, false);

    axp192_set_speaker(false);
    // Hardware-reset the panel through IO4 so the init list never runs on a
    // leftover state (boot, probe or a previous firmware).
    axp192_set_lcd_reset(false);
    vTaskDelay(pdMS_TO_TICKS(30));
    axp192_set_lcd_reset(true);
    vTaskDelay(pdMS_TO_TICKS(120));
    axp192_set_backlight(100);
    // GPIO1 / green LED stays in default power indication mode (0x92=0x02, 0x9A=0xFF).
    return ESP_OK;
}

int axp192_battery_percent(bool *charging)
{
    uint8_t buf[4] = {0};
    if (axp192_read(0x78, buf, sizeof(buf)) != ESP_OK) return -1;
    uint16_t voltage = (uint16_t)((buf[0] << 4) + buf[1]);
    uint16_t current = (uint16_t)((buf[2] << 5) + buf[3]);
    int percent = voltage > 3150 ? (int)((voltage - 3075) * 0.16f)
                : voltage > 2690 ? (int)((voltage - 2690) * 0.027f)
                : 0;
    if (current > 16) percent -= 16;
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    if (charging) {
        uint8_t status = 0;
        *charging = axp192_read(0x00, &status, 1) == ESP_OK && (status & 0x04) != 0;
    }
    return percent;
}
