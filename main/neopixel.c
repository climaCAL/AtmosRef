#include "neopixel.h"

#include "driver/gpio.h"
#include "led_strip.h"
#include "esp_log.h"

static const char *TAG = "neopixel";

// Pin & strip configuration
#define NEOPIXEL_GPIO 9
#define NEOPIXEL_PWR_GPIO 20
#define NEOPIXEL_LED_COUNT 1
#define NEOPIXEL_RMT_HZ (10 * 1000 * 1000) /* 10 MHz */

static led_strip_handle_t s_strip;

// Public API

void neopixel_init(void)
{
    ESP_LOGI(TAG, "Initializing NeoPixel on GPIO %d", NEOPIXEL_GPIO);

    /* Enable LED power rail */
    gpio_reset_pin(NEOPIXEL_PWR_GPIO);
    gpio_set_direction(NEOPIXEL_PWR_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(NEOPIXEL_PWR_GPIO, 1);

    led_strip_config_t strip_cfg = {
        .strip_gpio_num = NEOPIXEL_GPIO,
        .max_leds = NEOPIXEL_LED_COUNT,
    };

    led_strip_rmt_config_t rmt_cfg = {
        .resolution_hz = NEOPIXEL_RMT_HZ,
        .flags.with_dma = false,
    };

    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_cfg, &rmt_cfg, &s_strip));
    led_strip_clear(s_strip);
}

void neopixel_set_color(uint8_t r, uint8_t g, uint8_t b)
{
    led_strip_set_pixel(s_strip, 0, r, g, b);
    led_strip_refresh(s_strip);
}
