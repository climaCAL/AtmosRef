#pragma once

#include "esp_err.h"
#include <stdint.h>

// Identifiants uniques pour chaque paramètre Modbus
typedef enum {
  CID_SEN0438_TEMP = 0,
  CID_SEN0438_HUMIDITY,
  CID_SEN0482_ANGLE,
  CID_SEN0482_DIR16,
  CID_SEN0483_SPEED,
  CID_SEN0644_LUX_HI,
  CID_SEN0644_LUX_LO,
  CID_MAX
} sensor_cid_t;

/**
 * @brief Enregistre le dictionnaire de capteurs auprès du master Modbus.
 */
esp_err_t sensors_register(void);

/**
 * @brief Tâche de lecture périodique des capteurs.
 */
void modbus_polling_task(void *arg);

/**
 * @brief Helper pour lire un registre spécifique.
 */
esp_err_t read_register(void *mb_handle, sensor_cid_t cid, uint16_t *out_value);