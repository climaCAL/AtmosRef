#pragma once

/*
 * modbus_master.h — Generic Modbus RTU master driver
 */

#include "esp_err.h"
#include "mbcontroller.h"

/**
 * @brief Initialise the shared Modbus RTU master (UART + RS-485 mode).
 *
 * @return ESP_OK on success, ESP_FAIL or a driver error code otherwise.
 */
esp_err_t modbus_master_init(void);

/**
 * @brief Register a sensor's parameter descriptor table with the master.
 *
 * @param descriptors  Array of mb_parameter_descriptor_t entries.
 * @param count        Number of entries in the array.
 * @return ESP_OK on success, ESP_ERR_NO_MEM if the internal table is full,
 *         ESP_ERR_INVALID_STATE if called after modbus_master_start().
 */
esp_err_t modbus_master_register(const mb_parameter_descriptor_t *descriptors,
                                 uint16_t count);

/**
 * @brief Commit all registered descriptors and start the Modbus master.
 *
 * @return ESP_OK on success, or a Modbus stack error code otherwise.
 */
esp_err_t modbus_master_start(void);

/**
 * @brief Return the opaque master handle for use with mbc_master_* APIs.
 *
 * Valid only after modbus_master_start() returns ESP_OK.
 */
void *modbus_master_get_handle(void);
