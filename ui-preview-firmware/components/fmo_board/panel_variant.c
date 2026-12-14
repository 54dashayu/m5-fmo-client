#include "panel_variant.h"
#include "sdkconfig.h"

#ifndef CONFIG_FMO_BOARD_CORE2AWS

fmo_panel_t fmo_panel_detect(void) { return FMO_PANEL_UNKNOWN; }
fmo_panel_t fmo_panel_variant(void) { return FMO_PANEL_UNKNOWN; }

#else

#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include <stdint.h>

static const char *TAG = "panel";
#define PANEL_SCK 18
#define PANEL_MOSI 23
#define PANEL_MISO 38
#define PANEL_CS 5

static fmo_panel_t detected = FMO_PANEL_UNKNOWN;

static void bit_out(uint8_t value)
{
    for (int i = 7; i >= 0; i--) {
        gpio_set_level(PANEL_MOSI, (value >> i) & 1);
        gpio_set_level(PANEL_SCK, 1);
        esp_rom_delay_us(2);
        gpio_set_level(PANEL_SCK, 0);
        esp_rom_delay_us(2);
    }
}

static uint8_t bit_in(void)
{
    uint8_t value = 0;
    for (int i = 0; i < 8; i++) {
        gpio_set_level(PANEL_SCK, 1);
        esp_rom_delay_us(2);
        value = (uint8_t)((value << 1) | gpio_get_level(PANEL_MISO));
        gpio_set_level(PANEL_SCK, 0);
        esp_rom_delay_us(2);
    }
    return value;
}

static void write_cmd(uint8_t cmd, const uint8_t *data, size_t len)
{
    gpio_set_level(PANEL_CS, 0);
    bit_out(cmd);
    for (size_t i = 0; i < len; i++) bit_out(data[i]);
    bit_out(0x00); // NOP before CS rises, matching LGVL panel probe timing.
    gpio_set_level(PANEL_CS, 1);
}

static void nop_pulses(void)
{
    gpio_set_level(PANEL_MOSI, 0);
    for (int i = 0; i < 8; i++) {
        gpio_set_level(PANEL_SCK, 1);
        esp_rom_delay_us(2);
        gpio_set_level(PANEL_SCK, 0);
        esp_rom_delay_us(2);
    }
}

static uint8_t read_byte(uint8_t cmd)
{
    gpio_set_level(PANEL_CS, 0);
    bit_out(cmd);
    uint8_t value = bit_in();
    gpio_set_level(PANEL_CS, 1);
    nop_pulses(); // Panel_LCD sends its closing NOP with CS high after a read.
    return (uint8_t)((value >> 1) & 0x7F);
}

static uint8_t read_param(uint8_t cmd, uint8_t index)
{
    uint8_t sel = (uint8_t)(0x10 | index);
    write_cmd(0xD9, &sel, 1);
    return read_byte(cmd);
}

fmo_panel_t fmo_panel_detect(void)
{
    if (detected != FMO_PANEL_UNKNOWN) return detected;

#if defined(CONFIG_FMO_CORE2_PANEL_E)
    detected = FMO_PANEL_ILI9342E;
    ESP_LOGI(TAG, "panel forced ILI9342E by Kconfig (no bus probe)");
    return detected;
#elif defined(CONFIG_FMO_CORE2_PANEL_C)
    detected = FMO_PANEL_ILI9342C;
    ESP_LOGI(TAG, "panel forced ILI9342C by Kconfig (no bus probe)");
    return detected;
#else

    gpio_config_t out = {
        .pin_bit_mask = (1ULL << PANEL_SCK) | (1ULL << PANEL_MOSI) | (1ULL << PANEL_CS),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config_t in = {.pin_bit_mask = (1ULL << PANEL_MISO), .mode = GPIO_MODE_INPUT};
    if (gpio_config(&out) != ESP_OK || gpio_config(&in) != ESP_OK) {
        ESP_LOGE(TAG, "panel probe GPIO setup failed; assuming ILI9342C");
        detected = FMO_PANEL_ILI9342C;
        return detected;
    }
    gpio_set_level(PANEL_CS, 1);
    gpio_set_level(PANEL_SCK, 0);
    gpio_set_level(PANEL_MOSI, 0);

    // Start from a known panel state and leave one behind: probing must not
    // inherit or leak extended-command state into the real init sequence.
    write_cmd(0x01, NULL, 0);
    esp_rom_delay_us(150000);

    write_cmd(0xD9, (const uint8_t[]){0x00}, 1);
    write_cmd(0xDD, (const uint8_t[]){0x01}, 1);
    write_cmd(0xCB, (const uint8_t[]){0x1C}, 1);
    uint8_t k0 = read_param(0xDD, 1);
    uint8_t k1 = read_param(0xCB, 1);
    write_cmd(0xD9, (const uint8_t[]){0x00}, 1);

    // 0x7f/0xff means MISO is not driven by the panel (SDO not wired): the
    // variant cannot be told apart on the bus, so do not touch C8h/VCOM.
    if (k0 == 0x7F || k0 == 0xFF || k0 == 0x00 || k1 == 0x7F || k1 == 0xFF) {
        ESP_LOGW(TAG, "ILI9342 read-back unusable (DDh:%02x CBh:%02x, MISO floating); falling back to ILI9342C", k0, k1);
        write_cmd(0x01, NULL, 0);
        esp_rom_delay_us(150000);
        detected = FMO_PANEL_ILI9342C;
        return detected;
    }

    if (k0 == 0x01 && k1 == 0x1C) {
        detected = FMO_PANEL_ILI9342E;
        ESP_LOGI(TAG, "ILI9342 read-back DDh:%02x CBh:%02x -> ILI9342E", k0, k1);
        write_cmd(0x01, NULL, 0);
        esp_rom_delay_us(150000);
        return detected;
    }

    write_cmd(0xC8, (const uint8_t[]){0xFF, 0x93, 0x42}, 3);
    uint8_t k2 = read_param(0xD3, 2);
    uint8_t k3 = read_param(0xD3, 3);
    write_cmd(0xD9, (const uint8_t[]){0x00}, 1);
    write_cmd(0x01, NULL, 0);
    esp_rom_delay_us(150000);
    if (k2 == 0x13 && k3 == 0x42) {
        detected = FMO_PANEL_ILI9342C;
        ESP_LOGI(TAG, "ILI9342 read-back DDh:%02x CBh:%02x ID4:%02x%02x -> ILI9342C", k0, k1, k2, k3);
        return detected;
    }

    ESP_LOGW(TAG, "ILI9342 read-back DDh:%02x CBh:%02x ID4:%02x%02x -> unknown, assuming ILI9342C", k0, k1, k2, k3);
    detected = FMO_PANEL_ILI9342C;
    return detected;
#endif
}

fmo_panel_t fmo_panel_variant(void) { return detected; }

#endif
