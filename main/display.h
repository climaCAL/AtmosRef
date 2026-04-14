#pragma once

#include "esp_lcd_panel_ops.h"

/**
 * @brief Initialize the ILI9341 SPI display panel and turn on its backlight.
 *
 * @param[out] out_panel  Handle to the initialized panel — pass to lvgl_port_init().
 * @param[out] out_io     Handle to the panel IO — pass to lvgl_port_init().
 */
void display_init(esp_lcd_panel_handle_t *out_panel,
                  esp_lcd_panel_io_handle_t *out_io);
