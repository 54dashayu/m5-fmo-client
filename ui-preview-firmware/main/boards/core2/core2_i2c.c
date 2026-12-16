#include "boards/core2/core2_i2c.h"
#include "driver/i2c.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define CORE2_I2C_PORT I2C_NUM_0
#define CORE2_I2C_SDA 21
#define CORE2_I2C_SCL 22
#define CORE2_I2C_FREQ_HZ 100000

static bool installed;

esp_err_t core2_i2c_init(void)
{
    if (installed) return ESP_OK;
    i2c_config_t cfg = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = CORE2_I2C_SDA,
        .scl_io_num = CORE2_I2C_SCL,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = CORE2_I2C_FREQ_HZ,
    };
    esp_err_t err = i2c_param_config(CORE2_I2C_PORT, &cfg);
    if (err == ESP_OK) err = i2c_driver_install(CORE2_I2C_PORT, I2C_MODE_MASTER, 0, 0, 0);
    if (err == ESP_OK) installed = true;
    return err;
}

esp_err_t core2_i2c_read(uint8_t addr, uint8_t reg, uint8_t *buf, size_t len)
{
    esp_err_t err = core2_i2c_init();
    if (err != ESP_OK) return err;
    return i2c_master_write_read_device(CORE2_I2C_PORT, addr, &reg, 1, buf, len, pdMS_TO_TICKS(100));
}

esp_err_t core2_i2c_write(uint8_t addr, uint8_t reg, uint8_t value)
{
    esp_err_t err = core2_i2c_init();
    if (err != ESP_OK) return err;
    uint8_t data[2] = {reg, value};
    return i2c_master_write_to_device(CORE2_I2C_PORT, addr, data, sizeof(data), pdMS_TO_TICKS(100));
}
