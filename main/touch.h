#pragma once

#include "driver/i2c_master.h"
#include "esp_lcd_touch.h"

/**
 * @brief Shared I2C master bus created by touch_init().
 *        Other modules (e.g. lux.c) may add devices onto this bus.
 */
extern i2c_master_bus_handle_t touch_i2c_bus;

/**
 * @brief Initialize the GT911 I2C touch controller.
 *
 * @param[out] out_tp  Handle to the initialized touch device.
 */
void touch_init(esp_lcd_touch_handle_t *out_tp);
