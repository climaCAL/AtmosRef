#pragma once

/*
 * light_sensor.h — DFRobot SEN0644 illuminance sensor (Modbus RTU)
 *
 * Depends on modbus_master being initialised and started before the
 * light_sensor_task is created.
 */

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Register the SEN0644 parameter descriptors with the shared
 *        Modbus master.
 *
 * Must be called after modbus_master_init() and before
 * modbus_master_start().
 *
 * @return ESP_OK on success, or an error code from modbus_master_register().
 */
esp_err_t light_sensor_register(void);

/**
 * @brief FreeRTOS task: poll the SEN0644 and forward lux readings to
 *        sky_cover_update_from_lux().
 *
 * Create this task after modbus_master_start() returns ESP_OK.
 */
void light_sensor_task(void *arg);

#ifdef __cplusplus
}
#endif
