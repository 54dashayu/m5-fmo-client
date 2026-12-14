#include "boards/core2/core2.h"
#include "boards/core2/axp192.h"
#include "battery.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <stdatomic.h>

// AXP192 power, touch scan and LED strip live in their own board modules.
void core2_power_init(void) { (void)axp192_init(); core2_touch_init(); }

// Cached like the M5 build: the UI refreshes every 150 ms and the web API polls
// on demand, so reading AXP192 on the caller's thread would put two I2C
// transactions in front of the shared bus (touch polls it every 20 ms) and could
// block a redraw for the full 100 ms driver timeout.
static atomic_int reading = ATOMIC_VAR_INIT(-1); // -1 unknown, else percent | charging<<8

static void battery_sample(void *arg)
{
    (void)arg;
    for (;;) {
        bool charging = false;
        int percent = axp192_battery_percent(&charging);
        atomic_store(&reading, percent < 0 ? -1 : (percent | (charging ? 256 : 0)));
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

void battery_init(void)
{
    if (xTaskCreate(battery_sample, "battery", 2560, NULL, 1, NULL) != pdPASS)
        ESP_LOGW("battery", "sample task allocation failed; battery stays unknown");
}

void battery_view(int *percent, bool *charging)
{
    int r = atomic_load(&reading);
    *percent = r < 0 ? -1 : (r & 255);
    *charging = r >= 0 && (r & 256) != 0;
}
