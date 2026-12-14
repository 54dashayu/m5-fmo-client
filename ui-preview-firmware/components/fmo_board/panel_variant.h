#pragma once

typedef enum {
    FMO_PANEL_UNKNOWN = 0,
    FMO_PANEL_ILI9342C,
    FMO_PANEL_ILI9342E,
} fmo_panel_t;

// Performs a one-time SPI read-back probe. Safe to call before display init.
fmo_panel_t fmo_panel_detect(void);
fmo_panel_t fmo_panel_variant(void);
