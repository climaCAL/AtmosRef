#include "display.h"

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_ili9341.h"
#include "esp_log.h"

static const char *TAG = "display";

// SPI & pin configuration
#define LCD_HOST SPI2_HOST
#define LCD_PIXEL_CLOCK_HZ (20 * 1000 * 1000)

#define PIN_SCLK 21
#define PIN_MOSI 22
#define PIN_MISO 23
#define PIN_DC 14
#define PIN_RST 8
#define PIN_CS 15
#define PIN_BK_LIGHT 7
#define BK_LIGHT_ON_LEVEL 1

#define LCD_H_RES 320
#define LCD_V_RES 480
#define LCD_CMD_BITS 8
#define LCD_PARAM_BITS 8

// Public API

void display_init(esp_lcd_panel_handle_t *out_panel,
                  esp_lcd_panel_io_handle_t *out_io)
{
    /* Backlight off during init */
    gpio_config_t bk_cfg = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 1ULL << PIN_BK_LIGHT,
    };
    ESP_ERROR_CHECK(gpio_config(&bk_cfg));

    /* SPI bus */
    ESP_LOGI(TAG, "Initialize SPI bus");
    spi_bus_config_t bus_cfg = {
        .sclk_io_num = PIN_SCLK,
        .mosi_io_num = PIN_MOSI,
        .miso_io_num = PIN_MISO,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = LCD_H_RES * 80 * sizeof(uint16_t),
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &bus_cfg, SPI_DMA_CH_AUTO));

    /* Panel IO */
    ESP_LOGI(TAG, "Install panel IO");
    esp_lcd_panel_io_spi_config_t io_cfg = {
        .dc_gpio_num = PIN_DC,
        .cs_gpio_num = PIN_CS,
        .pclk_hz = LCD_PIXEL_CLOCK_HZ,
        .lcd_cmd_bits = LCD_CMD_BITS,
        .lcd_param_bits = LCD_PARAM_BITS,
        .spi_mode = 0,
        .trans_queue_depth = 10,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(
        (esp_lcd_spi_bus_handle_t)LCD_HOST, &io_cfg, out_io));

    /* ILI9341 panel driver */
    ESP_LOGI(TAG, "Install ILI9341 driver");
    esp_lcd_panel_dev_config_t panel_cfg = {
        .reset_gpio_num = PIN_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_ili9341(*out_io, &panel_cfg, out_panel));

    ESP_ERROR_CHECK(esp_lcd_panel_reset(*out_panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(*out_panel));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(*out_panel, true));
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(*out_panel, true, false));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(*out_panel, true));

    /* Backlight on */
    ESP_LOGI(TAG, "Turn on backlight");
    gpio_set_level(PIN_BK_LIGHT, BK_LIGHT_ON_LEVEL);
}
