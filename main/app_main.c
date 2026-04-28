/*
 * app_main.c — Startup example
 *
 * Pattern to follow when adding a new sensor:
 *   1. Create sensor_foo.h / sensor_foo.c following the light_sensor pattern.
 *   2. Add a CID block in sensor_foo.c that doesn't overlap light_sensor's.
 *   3. Call sensor_foo_register() here, between modbus_master_init() and
 *      modbus_master_start().
 *   4. Create the sensor_foo_task after modbus_master_start().
 */

#include "modbus_master.h"
#include "light_sensor.h"
// #include "temp_sensor.h"   // ← future sensor, same pattern

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "APP";

void app_main(void)
{
    ESP_ERROR_CHECK(modbus_master_init());

    // Register every sensor before starting the master.
    ESP_ERROR_CHECK(light_sensor_register());
    // ESP_ERROR_CHECK(temp_sensor_register());   // ← uncomment when ready

    ESP_ERROR_CHECK(modbus_master_start());

    // Create sensor tasks after the master is running.
    xTaskCreate(light_sensor_task, "light_sensor", 4096, NULL, 5, NULL);
    // xTaskCreate(temp_sensor_task, "temp_sensor",  4096, NULL, 5, NULL);

    ESP_LOGI(TAG, "All sensors started.");
}
