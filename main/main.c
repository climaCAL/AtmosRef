#include "light_sensor.h"
#include "neopixel.h"
#include "display.h"
#include "touch.h"
#include "lvgl_port.h"
#include "lux.h"
#include "ui/ui.h"
#include "ui/ui_LumScreen.h"
#include "ui/ui_DHT11Screen.h"

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <dht.h>

#define DHT11_GPIO 3
#define SENSOR_TYPE DHT_TYPE_DHT11

// ---------------------------------------------------------------------------
// Lux polling task
// ---------------------------------------------------------------------------
/*
static void lux_task(void *arg)
{
    char buf[32];
    const float MAX_LUX_RANGE = 1000.0f;

    while (1)
    {
        float lux = lux_read();

        lvgl_port_lock();
        if (lux >= 0.0f)
        {
            // Update Label
            snprintf(buf, sizeof(buf), "%.2f", lux);

            // Update Arc
            int arc_val = (int)lux;
            if (arc_val > (int)MAX_LUX_RANGE)
                arc_val = (int)MAX_LUX_RANGE;

            lv_arc_set_value(ui_LuxArc, arc_val);
        }
        else
        {
            snprintf(buf, sizeof(buf), "---");
            lv_arc_set_value(ui_LuxArc, 0);
        }

        lv_label_set_text(ui_LumValue, buf);
        lvgl_port_unlock();

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
*/

// ---------------------------------------------------------------------------
// DHT11 polling task (reads every 2 sec — sensor minimum recovery time)
// ---------------------------------------------------------------------------
static void dht11_task(void *arg)
{
    char t_buf[16], h_buf[16];
    float temperature, humidity;

    while (1)
    {
        if (dht_read_float_data(SENSOR_TYPE, DHT11_GPIO, &humidity, &temperature) == ESP_OK)
        {
            printf("Humidity: %.1f%% Temp: %.1fC\n", humidity, temperature);
            snprintf(t_buf, sizeof(t_buf), "%.1f °C", temperature);
            snprintf(h_buf, sizeof(h_buf), "%.1f %%", humidity);
            lv_label_set_text(ui_TempValue, t_buf);
            lv_label_set_text(ui_HumValue, h_buf);
        }
        else
            printf("Could not read data from sensor\n");

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

// ---------------------------------------------------------------------------
// Monitor task
// ---------------------------------------------------------------------------
void monitor_task(void *pvParameter)
{
    while (1)
    {
        // Heap Info
        uint32_t free_heap = esp_get_free_heap_size();
        uint32_t min_free_heap = esp_get_minimum_free_heap_size();

        // Specific Memory Capabilities (Internal RAM)
        multi_heap_info_t info;
        heap_caps_get_info(&info, MALLOC_CAP_8BIT);

        // Print to console
        printf("\n--- System Monitor ---\n");
        printf("Free Heap:      %lu bytes\n", free_heap);
        printf("Min Ever Free:  %lu bytes\n", min_free_heap);
        printf("Largest Block:  %zu bytes\n", info.largest_free_block);
        printf("Total Allocated:%zu bytes\n", info.total_allocated_bytes);
        printf("----------------------\n");

        // vTaskDelay(pdMS_TO_TICKS(2000)); // Print every 2 seconds
    }
}

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------
void app_main(void)
{
    // xTaskCreate(&monitor_task, "monitor_task", 2048, NULL, 5, NULL);
    
    ESP_ERROR_CHECK(master_init());
    // vTaskDelay(pdMS_TO_TICKS(100));
    xTaskCreate(light_sensor_task, "light_sensor", 4096, NULL, 5, NULL);

    // neopixel_init();

    // esp_lcd_panel_handle_t panel;
    // esp_lcd_panel_io_handle_t io;
    // display_init(&panel, &io);

    // esp_lcd_touch_handle_t tp;
    // touch_init(&tp);

    // lux_init();

    // lvgl_port_init(panel, io, tp); /* registers display as LVGL default */

    // lvgl_port_lock();
    // ui_init(); /* ui_init uses lv_disp_get_default() internally */
    // lvgl_port_unlock();

    // // xTaskCreate(lux_task, "lux", 2048, NULL, 1, NULL);
    // xTaskCreate(dht11_task, "dht11", configMINIMAL_STACK_SIZE * 3, NULL, 5, NULL);
}
