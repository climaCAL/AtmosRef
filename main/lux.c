#include "lux.h"
#include "touch.h"

#include <math.h>

#include "driver/i2c_master.h"
#include "esp_log.h"

static const char *TAG = "lux";

// MAX44009 configuration
#define MAX44009_I2C_ADDR 0x4A
#define MAX44009_REG_CONFIG 0x02
#define MAX44009_REG_LUX_HIGH 0x03
#define MAX44009_CONFIG_CONT 0x40 // Continuous mode, 800 ms integration

// Reuse the I2C bus opened by touch_init()
#define I2C_PORT I2C_NUM_0
#define I2C_TIMEOUT_MS 100

static i2c_master_dev_handle_t s_dev;

// Public API

void lux_init(void)
{
    ESP_LOGI(TAG, "Initializing MAX44009 at I2C addr 0x%02X", MAX44009_I2C_ADDR);

    // touch_init() already called i2c_new_master_bus() on I2C_NUM_0;
    // here we only add the MAX44009 device onto that same bus.
    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = MAX44009_I2C_ADDR,
        .scl_speed_hz = 400000,
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(touch_i2c_bus, &dev_cfg, &s_dev));

    // Configure: continuous mode, 800 ms integration time
    uint8_t cfg_cmd[2] = {MAX44009_REG_CONFIG, MAX44009_CONFIG_CONT};
    esp_err_t err = i2c_master_transmit(s_dev, cfg_cmd, sizeof(cfg_cmd), I2C_TIMEOUT_MS);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to configure MAX44009: %s", esp_err_to_name(err));
    }
}

float lux_read(void)
{
    // Point to the high-byte lux register
    uint8_t reg = MAX44009_REG_LUX_HIGH;
    uint8_t data[2] = {0, 0};

    esp_err_t err = i2c_master_transmit_receive(s_dev,
                                                &reg, 1,
                                                data, sizeof(data),
                                                I2C_TIMEOUT_MS);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to read lux data: %s", esp_err_to_name(err));
        return -1.0f;
    }

    // MAX44009 encoding: high byte = [exponent(4) | mantissa_high(4)]
    //                    low  byte = [xxxx | mantissa_low(4)]
    int exponent = (data[0] & 0xF0) >> 4;
    int mantissa = ((data[0] & 0x0F) << 4) | (data[1] & 0x0F);
    float lux = powf(2.0f, exponent) * mantissa * 0.045f;

    ESP_LOGD(TAG, "exp=%d mant=%d lux=%.2f", exponent, mantissa, lux);
    return lux;
}
