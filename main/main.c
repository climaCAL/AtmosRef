#include "light_sensor.h"
#include "neopixel.h"
#include "display.h"
#include "touch.h"
#include "lvgl_port.h"
#include "lux.h"
#include "ui/ui.h"
#include "sky_cover.h"

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <dht.h>

#define DHT11_GPIO 3
#define SENSOR_TYPE DHT_TYPE_DHT11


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

    esp_lcd_panel_handle_t panel;
    esp_lcd_panel_io_handle_t io;
    display_init(&panel, &io);

    esp_lcd_touch_handle_t tp;
    touch_init(&tp);

    lvgl_port_init(panel, io, tp); // registers display as LVGL default

    lvgl_port_lock();
    ui_init(); // ui_init uses lv_disp_get_default() internally
    sky_cover_init();
    lvgl_port_unlock();
    
    neopixel_init();

    ESP_ERROR_CHECK(master_init());
    xTaskCreate(light_sensor_task, "light_sensor", 4096, NULL, 5, NULL);
}
