#include "dht11.h"
#include "display.h"
#include "light_sensor.h"
#include "lvgl_port.h"
#include "modbus_master.h"
#include "neopixel.h"
#include "sky_cover.h"
#include "touch.h"
#include "ui/ui.h"
#include "wind_barb.h"

#include "esp_log.h"
#include "freertos/task.h"
#include "mbcontroller.h"
#include "wind_sensors.h"
#include <dht.h>
#include <math.h>
#include <stdio.h>

static const char *TAG = "APP";

// ---------------------------------------------------------------------------
// Monitor task
// ---------------------------------------------------------------------------
// void monitor_task(void *pvParameter) {
//   while (1) {
//     // Heap Info
//     uint32_t free_heap = esp_get_free_heap_size();
//     uint32_t min_free_heap = esp_get_minimum_free_heap_size();

//     // Specific Memory Capabilities (Internal RAM)
//     multi_heap_info_t info;
//     heap_caps_get_info(&info, MALLOC_CAP_8BIT);

//     // Print to console
//     printf("\n--- System Monitor ---\n");
//     printf("Free Heap:      %lu bytes\n", free_heap);
//     printf("Min Ever Free:  %lu bytes\n", min_free_heap);
//     printf("Largest Block:  %zu bytes\n", info.largest_free_block);
//     printf("Total Allocated:%zu bytes\n", info.total_allocated_bytes);
//     printf("----------------------\n");

//     // vTaskDelay(pdMS_TO_TICKS(2000)); // Print every 2 seconds
//   }
// }

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------
static void wind_barb_timer_cb(lv_timer_t *t) {
  draw_wind_barb(65.0f, 90);
  lv_timer_del(t);
}

void app_main(void) {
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

  // lv_timer_create(wind_barb_timer_cb, 100, NULL); // 100 ms delay

  neopixel_init();

  ESP_ERROR_CHECK(modbus_master_init());
  ESP_ERROR_CHECK(sensors_register());
  ESP_ERROR_CHECK(modbus_master_start());

  // ESP_ERROR_CHECK(mbc_master_set_descriptor(sensor_dict, DICT_SIZE));

  ESP_LOGI(TAG, "Modbus RTU initialisé — démarrage du polling...");

  xTaskCreate(modbus_polling_task, "mb_poll", 4096, NULL, 5, NULL);

  // xTaskCreate(sensors_task, "sensors", 4096, NULL, 5, NULL);

  // xTaskCreate(wind_sensor_task, "wind_sensor", 4096, NULL, 5, NULL);
  // xTaskCreate(temp_hum_sensor_task, "temp_hum_sensor", 4096, NULL, 5, NULL);
  // xTaskCreate(dht11_task, "dht11", 4096, NULL, 5, NULL);

  // ESP_LOGI(TAG, "All sensors started.");
}
