#pragma once

#include <stdint.h>

/**
 * @brief Initialize the NeoPixel LED strip and its power GPIO.
 *        Must be called once before any other neopixel_* function.
 */
void neopixel_init(void);

/**
 * @brief Set the NeoPixel color immediately.
 *
 * @param r  Red   channel (0–255)
 * @param g  Green channel (0–255)
 * @param b  Blue  channel (0–255)
 */
void neopixel_set_color(uint8_t r, uint8_t g, uint8_t b);
