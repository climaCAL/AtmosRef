/*
 * DFRobot SEN0644 illuminance sensor (Modbus RTU)
 */

#include "light_sensor.h"
#include "board_config.h"
#include "modbus_master.h"
#include "sky_cover.h"

#include <inttypes.h>
#include <math.h>

#include "esp_log.h"
#include "freertos/task.h"

static const char *TAG = "LIGHT_SENSOR";

// SEN0644 register addresses
#define REG_LUX_HIGH 2 // High 16 bits of illuminance
#define REG_LUX_LOW 3  // Low  16 bits of illuminance

// Polling interval
#define POLL_INTERVAL_MS 100

// Raw lux value is scaled by 1000 by the sensor
#define LUX_SCALE_FACTOR 1000.0

// CID assignements
typedef enum {
  CID_LUX_HIGH = 0,
  CID_LUX_LOW,
  CID_LIGHT_COUNT,
} light_cid_t;

// Parameter storage
typedef struct {
  uint16_t lux_high;
  uint16_t lux_low;
} light_reg_params_t;

static light_reg_params_t s_regs = {0};

// Parameter descriptor table (sensor-private)
static const mb_parameter_descriptor_t s_descriptors[] = {
    {
        .cid = CID_LUX_HIGH,
        .param_key = "Lux_High",
        .param_units = "raw",
        .mb_slave_addr = MB_SLAVE_ADDR,
        .mb_param_type = MB_PARAM_HOLDING,
        .mb_reg_start = REG_LUX_HIGH,
        .mb_size = 1,
        .param_offset = offsetof(light_reg_params_t, lux_high),
        .param_type = PARAM_TYPE_U16,
        .param_size = 2,
        .param_opts = {{0, 0xFFFF, 0}},
        .access = PAR_PERMS_READ,
    },
    {
        .cid = CID_LUX_LOW,
        .param_key = "Lux_Low",
        .param_units = "raw",
        .mb_slave_addr = MB_SLAVE_ADDR,
        .mb_param_type = MB_PARAM_HOLDING,
        .mb_reg_start = REG_LUX_LOW,
        .mb_size = 1,
        .param_offset = offsetof(light_reg_params_t, lux_low),
        .param_type = PARAM_TYPE_U16,
        .param_size = 2,
        .param_opts = {{0, 0xFFFF, 0}},
        .access = PAR_PERMS_READ,
    },
};

/* ------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------ */

esp_err_t light_sensor_register(void) {
  return modbus_master_register(s_descriptors, sizeof(s_descriptors) /
                                                   sizeof(s_descriptors[0]));
}

void light_sensor_task(void *arg) {
  void *handle = modbus_master_get_handle();
  uint8_t type = 0;
  esp_err_t err;

  while (1) {
    double lux = -1.0;

    err = mbc_master_get_parameter(handle, CID_LUX_HIGH,
                                   (uint8_t *)&s_regs.lux_high, &type);
    if (err != ESP_OK) {
      ESP_LOGE(TAG, "Read Lux_High failed: 0x%x (%s)", (int)err,
               esp_err_to_name(err));
      goto next_cycle;
    }

    err = mbc_master_get_parameter(handle, CID_LUX_LOW,
                                   (uint8_t *)&s_regs.lux_low, &type);
    if (err != ESP_OK) {
      ESP_LOGE(TAG, "Read Lux_Low failed: 0x%x (%s)", (int)err,
               esp_err_to_name(err));
      goto next_cycle;
    }

    {
      // Combine both 16-bit halves into a 32-bit raw value, then scale.
      uint32_t raw =
          ((uint32_t)s_regs.lux_high << 16) | (uint32_t)s_regs.lux_low;
      lux = raw / LUX_SCALE_FACTOR;
      ESP_LOGI(TAG, "Illuminance: %.3f lux  (raw=0x%08" PRIx32 ")", lux, raw);
    }

  next_cycle:
    sky_cover_update_from_lux(lux);
    vTaskDelay(pdMS_TO_TICKS(POLL_INTERVAL_MS));
  }
}
