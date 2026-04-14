#pragma once

#include <stdint.h>

/**
 * @brief Initialize the MAX44009 ambient light sensor over I²C.
 *
 * Reuses the I²C master bus that was already opened by touch_init()
 * (I2C_NUM_0, SDA = GPIO19, SCL = GPIO18).
 *
 * Configures the sensor for continuous mode with an 800 ms integration
 * time (register 0x02 = 0x40).
 */
void lux_init(void);

/**
 * @brief Read the current illuminance from the MAX44009.
 *
 * Performs a blocking I²C read of the two lux-data registers (0x03-0x04)
 * and converts the raw exponent/mantissa encoding to lux.
 *
 * @return Illuminance in lux, or -1.0f on I²C error.
 */
float lux_read(void);
