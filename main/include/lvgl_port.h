#pragma once

#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_touch.h"
#include "lvgl.h"

/**
 * @brief Wire LVGL to the display and touch drivers, start the tick
 *        timer and the LVGL task.
 *
 * @param panel      Initialized LCD panel handle (from display_init).
 * @param io         Initialized panel IO handle  (from display_init).
 * @param tp         Initialized touch handle     (from touch_init).
 * @return           The registered LVGL display — pass it to ui_init().
 */
lv_disp_t *lvgl_port_init(esp_lcd_panel_handle_t panel,
                           esp_lcd_panel_io_handle_t io,
                           esp_lcd_touch_handle_t tp);

/**
 * @brief Acquire the LVGL API mutex.
 *        Call before any lv_* function outside the LVGL task.
 */
void lvgl_port_lock(void);

/**
 * @brief Release the LVGL API mutex.
 */
void lvgl_port_unlock(void);
