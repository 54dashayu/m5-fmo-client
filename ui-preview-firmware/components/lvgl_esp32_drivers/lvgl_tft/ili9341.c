/**
 * @file ili9341.c
 *
 */

/*********************
 *      INCLUDES
 *********************/
#include "ili9341.h"
#include "disp_spi.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#ifdef CONFIG_FMO_BOARD_CORE2AWS
#include "panel_variant.h"
#endif

/*********************
 *      DEFINES
 *********************/
 #define TAG "ILI9341"

/**********************
 *      TYPEDEFS
 **********************/

/*The LCD needs a bunch of command/argument values to be initialized. They are stored in this struct. */
typedef struct {
    uint8_t cmd;
    uint8_t data[16];
    uint8_t databytes; //No of data in data; bit 7 = delay after set; 0xFF = end of cmds.
} lcd_init_cmd_t;

/**********************
 *  STATIC PROTOTYPES
 **********************/
static void ili9341_set_orientation(uint8_t orientation);

static void ili9341_send_cmd(uint8_t cmd);
static void ili9341_send_data(void * data, uint16_t length);
static void ili9341_send_color(void * data, uint16_t length);

/**********************
 *  STATIC VARIABLES
 **********************/

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void ili9341_init(void)
{
	lcd_init_cmd_t ili_init_cmds[]={
		{0xCF, {0x00, 0xC9, 0X30}, 3},
		{0xED, {0x64, 0x03, 0X12, 0X81}, 4},
		{0xE8, {0x85, 0x01, 0x7A}, 3},
		{0xCB, {0x39, 0x2C, 0x00, 0x34, 0x02}, 5},
		{0xF7, {0x20}, 1},
		{0xEA, {0x00, 0x00}, 2},
		{0xC0, {0x1B}, 1},          /*Power control*/
		{0xC1, {0x00}, 1},          /*Power control */
		{0xC5, {0x44, 0x30}, 2},    /*VCOM control*/
		{0xC7, {0xB6}, 1},          /*VCOM control*/
		{0x36, {0x08}, 1},          /*Memory Access Control*/
		{0x3A, {0x55}, 1},			/*Pixel Format Set*/
		{0xB1, {0x00, 0x1A}, 2},
		{0xB6, {0x0A, 0xA2}, 2},
		{0xF2, {0x00}, 1},
		{0x26, {0x01}, 1},
		{0xE0, {0x0F, 0x2A, 0x28, 0x08, 0x0E, 0x08, 0x54, 0XA9, 0x43, 0x0A, 0x0F, 0x00, 0x00, 0x00, 0x00}, 15},
		{0XE1, {0x00, 0x15, 0x17, 0x07, 0x11, 0x06, 0x2B, 0x56, 0x3C, 0x05, 0x10, 0x0F, 0x3F, 0x3F, 0x0F}, 15},
		{0x2A, {0x00, 0x00, 0x00, 0xEF}, 4},
		{0x2B, {0x00, 0x00, 0x01, 0x3f}, 4},
		{0x2C, {0}, 0},
		{0x11, {0}, 0x80},
		{0x29, {0}, 0x80},
		{0, {0}, 0xff},
	};

#ifdef CONFIG_FMO_BOARD_CORE2AWS
	/* ILI9342C panel values taken verbatim from the M5Stack Core2 factory
	   firmware (Core2-for-AWS-IoT-Kit, components/core2forAWS/tft/ili9341.c).
	   The M5 FIRE table above uses different power/VCOM/gamma values and must
	   not be sent to a Core2 panel. */
	lcd_init_cmd_t ili9342c_cmds[] = {
		{0xCF, {0x00, 0x83, 0x30}, 3},
		{0xED, {0x64, 0x03, 0x12, 0x81}, 4},
		{0xE8, {0x85, 0x01, 0x79}, 3},
		{0xCB, {0x39, 0x2C, 0x00, 0x34, 0x02}, 5},
		{0xF7, {0x20}, 1},
		{0xEA, {0x00, 0x00}, 2},
		{0xC0, {0x26}, 1},                                            /* Power control */
		{0xC1, {0x11}, 1},                                            /* Power control */
		{0xC5, {0x35, 0x3E}, 2},                                      /* VCOM control */
		{0xC7, {0xBE}, 1},                                            /* VCOM control */
		{0x36, {0x28}, 1},                                            /* Memory access */
		{0x3A, {0x55}, 1},                                            /* 16 bit/pixel */
		{0xB1, {0x00, 0x1B}, 2},
		{0xF2, {0x08}, 1},
		{0x26, {0x01}, 1},
		{0xE0, {0x1F, 0x1A, 0x18, 0x0A, 0x0F, 0x06, 0x45, 0x87, 0x32, 0x0A, 0x07, 0x02, 0x07, 0x05, 0x00}, 15},
		{0xE1, {0x00, 0x25, 0x27, 0x05, 0x10, 0x09, 0x3A, 0x78, 0x4D, 0x05, 0x18, 0x0D, 0x38, 0x3A, 0x1F}, 15},
		{0x2A, {0x00, 0x00, 0x00, 0xEF}, 4},
		{0x2B, {0x00, 0x00, 0x01, 0x3F}, 4},
		{0x2C, {0}, 0},
		{0xB7, {0x07}, 1},
		{0xB6, {0x0A, 0x82, 0x27, 0x00}, 4},
		{0x11, {0}, 0x80},                                            /* Sleep out + 100 ms */
		{0x29, {0}, 0x80},                                            /* Display on + 100 ms */
		{0, {0}, 0xff},
	};
	lcd_init_cmd_t ili9342e_cmds[] = {
		{0x01, {0}, 0x80},                                            /* Software reset */
		{0xDD, {0x01}, 1},
		{0xD5, {0x00}, 1},
		{0xB1, {0x22}, 1},
		{0xC8, {0x38}, 1},
		{0xCB, {0x1C}, 1},
		{0xC9, {0x1A}, 1},
		{0xCA, {0x1A}, 1},
		{0xB7, {0x5A, 0x41, 0x11, 0x19}, 4},
		{0x3A, {0x55}, 1},
		{0xE4, {0x04,0x08,0x11,0x06,0x12,0x07,0x3A,0x76,0x47,0x07,0x0F,0x0A,0x11,0x19,0x05}, 15},
		{0xE5, {0x02,0x03,0x07,0x06,0x12,0x07,0x36,0x5F,0x48,0x06,0x10,0x0C,0x16,0x14,0x09}, 15},
		{0x11, {0}, 0x80},
		{0x29, {0}, 0x80},
		{0, {0}, 0xff},
	};
	lcd_init_cmd_t *cmds = ili9342c_cmds;
	if (fmo_panel_detect() == FMO_PANEL_ILI9342E) {
		ESP_LOGI(TAG, "using ILI9342E init list");
		cmds = ili9342e_cmds;
	} else {
		ESP_LOGI(TAG, "using ILI9342C init list");
	}
#else
	lcd_init_cmd_t *cmds = ili_init_cmds;
#endif

	//Initialize non-SPI GPIOs
    esp_rom_gpio_pad_select_gpio(ILI9341_DC);
	gpio_set_direction(ILI9341_DC, GPIO_MODE_OUTPUT);

#if ILI9341_USE_RST
    esp_rom_gpio_pad_select_gpio(ILI9341_RST);
	gpio_set_direction(ILI9341_RST, GPIO_MODE_OUTPUT);

	//Reset the display
	gpio_set_level(ILI9341_RST, 0);
	vTaskDelay(pdMS_TO_TICKS(100));
	gpio_set_level(ILI9341_RST, 1);
	vTaskDelay(pdMS_TO_TICKS(100));
#endif

	ESP_LOGI(TAG, "Initialization.");

	//Send all the commands
	uint16_t cmd = 0;
	while (cmds[cmd].databytes!=0xff) {
		ili9341_send_cmd(cmds[cmd].cmd);
		ili9341_send_data(cmds[cmd].data, cmds[cmd].databytes&0x1F);
		if (cmds[cmd].databytes & 0x80) {
			vTaskDelay(100 / portTICK_PERIOD_MS);
		}
		cmd++;
	}

    ili9341_set_orientation(CONFIG_LV_DISPLAY_ORIENTATION);

#ifdef CONFIG_FMO_CORE2_PANEL_SELFTEST
    /* Straight 2Ah/2Bh/2Ch fill: proves panel init + SPI wiring without LVGL. */
    {
        uint8_t xr[4] = {0x00, 0x00, 0x01, 0x3F}; /* 0..319 */
        uint8_t yr[4] = {0x00, 0x00, 0x00, 0xEF}; /* 0..239 */
        static uint16_t line[320];
        static const struct { uint16_t rgb; const char *name; } steps[] = {
            {0xF800, "RED"}, {0x07E0, "GREEN"}, {0x001F, "BLUE"},
        };
        for (unsigned s = 0; s < sizeof(steps) / sizeof(steps[0]); s++) {
            for (int i = 0; i < 320; i++) line[i] = steps[s].rgb;
            ili9341_send_cmd(0x2A); ili9341_send_data(xr, 4);
            ili9341_send_cmd(0x2B); ili9341_send_data(yr, 4);
            ili9341_send_cmd(0x2C);
            for (int y = 0; y < 240; y++) ili9341_send_data(line, sizeof(line));
            ESP_LOGW(TAG, "selftest: %s", steps[s].name);
            vTaskDelay(pdMS_TO_TICKS(900));
        }
    }
#endif

#if defined(CONFIG_FMO_BOARD_CORE2AWS)
	/* Core2 factory firmware always enables display inversion (0x21); without
	   it the IPS panel washes out and looks like garbage. */
	ili9341_send_cmd(0x21);
#elif ILI9341_INVERT_COLORS == 1
	ili9341_send_cmd(0x21);
#else
	ili9341_send_cmd(0x20);
#endif
}


void ili9341_flush(lv_disp_drv_t * drv, const lv_area_t * area, lv_color_t * color_map)
{
	uint8_t data[4];

	/*Column addresses*/
	ili9341_send_cmd(0x2A);
	data[0] = (area->x1 >> 8) & 0xFF;
	data[1] = area->x1 & 0xFF;
	data[2] = (area->x2 >> 8) & 0xFF;
	data[3] = area->x2 & 0xFF;
	ili9341_send_data(data, 4);

	/*Page addresses*/
	ili9341_send_cmd(0x2B);
	data[0] = (area->y1 >> 8) & 0xFF;
	data[1] = area->y1 & 0xFF;
	data[2] = (area->y2 >> 8) & 0xFF;
	data[3] = area->y2 & 0xFF;
	ili9341_send_data(data, 4);

	/*Memory write*/
	ili9341_send_cmd(0x2C);
	uint32_t size = lv_area_get_width(area) * lv_area_get_height(area);
	ili9341_send_color((void*)color_map, size * 2);
}

void ili9341_sleep_in()
{
	uint8_t data[] = {0x08};
	ili9341_send_cmd(0x10);
	ili9341_send_data(&data, 1);
}

void ili9341_sleep_out()
{
	uint8_t data[] = {0x08};
	ili9341_send_cmd(0x11);
	ili9341_send_data(&data, 1);
}

/**********************
 *   STATIC FUNCTIONS
 **********************/


static void ili9341_send_cmd(uint8_t cmd)
{
    disp_wait_for_pending_transactions();
    gpio_set_level(ILI9341_DC, 0);	 /*Command mode*/
    disp_spi_send_data(&cmd, 1);
}

static void ili9341_send_data(void * data, uint16_t length)
{
    disp_wait_for_pending_transactions();
    gpio_set_level(ILI9341_DC, 1);	 /*Data mode*/
    disp_spi_send_data(data, length);
}

static void ili9341_send_color(void * data, uint16_t length)
{
    disp_wait_for_pending_transactions();
    gpio_set_level(ILI9341_DC, 1);   /*Data mode*/
    disp_spi_send_colors(data, length);
}

static void ili9341_set_orientation(uint8_t orientation)
{
    // ESP_ASSERT(orientation < 4);

    const char *orientation_str[] = {
        "PORTRAIT", "PORTRAIT_INVERTED", "LANDSCAPE", "LANDSCAPE_INVERTED"
    };

    ESP_LOGI(TAG, "Display orientation: %s", orientation_str[orientation]);

#if defined CONFIG_LV_PREDEFINED_DISPLAY_M5STACK
    uint8_t data[] = {0x68, 0x68, 0x08, 0x08};
#elif defined (CONFIG_LV_PREDEFINED_DISPLAY_M5CORE2)
	/* Core2 factory firmware: LANDSCAPE (index 2) = 0x68. */
	uint8_t data[] = {0x68, 0x68, 0x08, 0x08};
#elif defined (CONFIG_LV_PREDEFINED_DISPLAY_WROVER4)
    uint8_t data[] = {0x6C, 0xEC, 0xCC, 0x4C};
#elif defined (CONFIG_LV_PREDEFINED_DISPLAY_NONE)
    uint8_t data[] = {0x08, 0xC8, 0x68, 0xA8};
#endif

    ESP_LOGI(TAG, "0x36 command value: 0x%02X", data[orientation]);

    ili9341_send_cmd(0x36);
    ili9341_send_data((void *) &data[orientation], 1);
}
