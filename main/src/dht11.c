/*
 * DHT11 sensor (temperature and humidity)
 */

#include "dht11.h"
#include "../ui/ui.h"
#include "board_config.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl_port.h"
#include <dht.h>
#include <stdio.h>

// DHT11 polling task (reads every 2 sec — sensor minimum recovery time)
void dht11_task(void *arg) {
  char t_buf[16], h_buf[16];
  float temperature, humidity;

  while (1) {
    if (dht_read_float_data(SENSOR_TYPE, DHT11_GPIO, &humidity, &temperature) ==
        ESP_OK) {
      printf("Humidity: %.1f%% Temp: %.1fC\n", humidity, temperature);
      snprintf(t_buf, sizeof(t_buf), "%.1f °C", temperature);
      snprintf(h_buf, sizeof(h_buf), "%.1f %%", humidity);
      lvgl_port_lock();
      lv_label_set_text(ui_TemperatureVal, t_buf);
      lv_label_set_text(ui_Temperature, t_buf);
      lv_label_set_text(ui_HumidityVal, h_buf);
      lvgl_port_unlock();
    } else
      printf("Could not read data from sensor\n");

    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}