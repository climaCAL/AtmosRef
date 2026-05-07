/*
 * Sensors: Light (SEN0644), Wind Speed (SEN0483), Wind Direction (SEN0482)
 */

#include "mb_sensors.h"
#include "board_config.h"
#include "esp_modbus_master.h"
#include "lvgl_port.h"
#include "modbus_master.h"
#include "sky_cover.h"
#include "wind_barb.h"

#include <inttypes.h>
#include <stdint.h>
#include <sys/_intsup.h>

#include "esp_log.h"
#include "freertos/task.h"
#include "ui.h"

static const char *TAG = "MODBUS_SENSORS";

// Register addresses
// SEN0644
#define REG_LUX_HIGH 2
#define REG_LUX_LOW 3

// SEN0483
#define REG_SPEED 0

// SEN0482
#define REG_DIR_CODE 1
#define REG_DIR_ANGLE 0

// Hum and Temp
#define REG_TEMP 1
#define REG_HUM 0

// Scaling factors
#define TEMP_SCALE 10.0f
#define HUM_SCALE 10.0f
#define ANGLE_SCALE 10.0f
#define SPEED_SCALE 10.0f
#define LUX_SCALE_FACTOR 1000.0f

#define M_S_TO_KNOT 1.943844f
#define M_S_TO_KMH 3.6f

// Polling interval
#define DELAY_MS 1000

// 16-point compass labels
static const char *dir16_str[] = {"N",  "NNE", "NE", "ENE", "E",  "ESE",
                                  "SE", "SSE", "S",  "SSO", "SO", "OSO",
                                  "O",  "ONO", "NO", "NNO"};

// Parameter descriptor table
static const mb_parameter_descriptor_t sensor_dict[] = {
    // CID_SEN0438_TEMP
    {
        .cid = CID_SEN0438_TEMP,
        .param_key = "Temp_Raw",
        .param_units = "raw",
        .mb_slave_addr = MB_TEMP_HUM_ADDR,
        .mb_param_type = MB_PARAM_READ,
        .mb_reg_start = REG_TEMP,
        .mb_size = 1,
        .param_offset = 0,
        .param_type = PARAM_TYPE_U16,
        .param_size = 2,
        .param_opts = {{0, 3599, 0}},
        .access = PAR_PERMS_READ,
    },
    // CID_SEN0438_HUMIDITY
    {
        .cid = CID_SEN0438_HUMIDITY,
        .param_key = "Hum_Raw",
        .param_units = "raw",
        .mb_slave_addr = MB_TEMP_HUM_ADDR,
        .mb_param_type = MB_PARAM_READ,
        .mb_reg_start = REG_HUM,
        .mb_size = 1,
        .param_offset = 0,
        .param_type = PARAM_TYPE_U16,
        .param_size = 2,
        .param_opts = {{0, 3599, 0}},
        .access = PAR_PERMS_READ,
    },
    // CID_SEN0482_ANGLE
    {
        .cid = CID_SEN0482_ANGLE,
        .param_key = "Wind_Dir_Angle",
        .param_units = "raw",
        .mb_slave_addr = MB_WIND_DIR_ADDR,
        .mb_param_type = MB_PARAM_READ,
        .mb_reg_start = REG_DIR_ANGLE,
        .mb_size = 1,
        .param_offset = 0,
        .param_type = PARAM_TYPE_U16,
        .param_size = 2,
        .param_opts = {{0, 3599, 0}},
        .access = PAR_PERMS_READ,
    },
    // CID_SEN0482_DIR16
    {
        .cid = CID_SEN0482_DIR16,
        .param_key = "Wind_Dir_Code",
        .param_units = "0-15",
        .mb_slave_addr = MB_WIND_DIR_ADDR,
        .mb_param_type = MB_PARAM_READ,
        .mb_reg_start = REG_DIR_CODE,
        .mb_size = 1,
        .param_offset = 0,
        .param_type = PARAM_TYPE_U16,
        .param_size = 2,
        .param_opts = {{0, 15, 0}},
        .access = PAR_PERMS_READ,
    },
    // CID_SEN0483_SPEED
    {
        .cid = CID_SEN0483_SPEED,
        .param_key = "Wind_Speed",
        .param_units = "raw",
        .mb_slave_addr = MB_WIND_SPEED_ADDR,
        .mb_param_type = MB_PARAM_READ,
        .mb_reg_start = REG_SPEED,
        .mb_size = 1,
        .param_offset = 0,
        .param_type = PARAM_TYPE_U16,
        .param_size = 2,
        .param_opts = {{0, 0xFFFF, 0}},
        .access = PAR_PERMS_READ,
    },
    // CID_SEN0644_LUX_HI (registre 0x0002)
    {.cid = CID_SEN0644_LUX_HI,
     .param_key = "LUX_HI",
     .param_units = "raw",
     .mb_slave_addr = MB_LIGHT_ADDR,
     .mb_param_type = MB_PARAM_READ,
     .mb_reg_start = REG_LUX_HIGH,
     .mb_size = 1,
     .param_offset = 0,
     .param_type = PARAM_TYPE_U16,
     .param_size = 2,
     .access = PAR_PERMS_READ},
    // CID_SEN0644_LUX_LO (registre 0x0003)
    {.cid = CID_SEN0644_LUX_LO,
     .param_key = "LUX_LO",
     .param_units = "raw",
     .mb_slave_addr = MB_LIGHT_ADDR,
     .mb_param_type = MB_PARAM_READ,
     .mb_reg_start = REG_LUX_LOW,
     .mb_size = 1,
     .param_offset = 0,
     .param_type = PARAM_TYPE_U16,
     .param_size = 2,
     .access = PAR_PERMS_READ},
};

/* ------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------ */

esp_err_t sensors_register(void) {
  return modbus_master_register(sensor_dict, CID_MAX);
}

static esp_err_t read_register(void *mb_handle, sensor_cid_t cid,
                               uint16_t *out_value) {
  uint8_t type;
  const mb_parameter_descriptor_t *desc = NULL;
  esp_err_t err = mbc_master_get_cid_info(mb_handle, (uint16_t)cid, &desc);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "CID %d invalide : %s", cid, esp_err_to_name(err));
    return err;
  }

  err = mbc_master_get_parameter(mb_handle, (uint16_t)cid, (uint8_t *)out_value,
                                 &type);
  if (err != ESP_OK) {
    ESP_LOGW(TAG, "Lecture CID %d ('%s') échouée : %s", cid,
             sensor_dict[cid].param_key, esp_err_to_name(err));
  }
  return err;
}

void modbus_polling_task(void *arg) {
  uint16_t raw = 0;

  float temp = -1.0;
  float hum = -1.0;
  float wind_dir_angle = -1.0;
  int wind_dir_code = -1;
  float wind_speed = -1.0;
  float lux = -1.0;

  esp_err_t err;
  void *handle = modbus_master_get_handle();

  while (1) {
    ESP_LOGI(TAG, "----- Lecture capteurs -----");

    // SEN0438 : Température & Humidité
    err = read_register(handle, CID_SEN0438_TEMP, &raw);
    if (err == ESP_OK) {
      temp = raw / TEMP_SCALE;
      ESP_LOGI(TAG, "[SEN0438] Température : %.1f °C", temp);
    }
    vTaskDelay(pdMS_TO_TICKS(DELAY_MS));

    err = read_register(handle, CID_SEN0438_HUMIDITY, &raw);
    if (err == ESP_OK) {
      hum = raw / HUM_SCALE;
      ESP_LOGI(TAG, "[SEN0438] Humidité    : %.1f %%RH", hum);
    }
    vTaskDelay(pdMS_TO_TICKS(DELAY_MS));

    // SEN0482 : Direction du vent
    err = read_register(handle, CID_SEN0482_ANGLE, &raw);
    if (err == ESP_OK) {
      wind_dir_angle = raw / ANGLE_SCALE;
      ESP_LOGI(TAG, "[SEN0482] Angle vent  : %.1f °", wind_dir_angle);
    }
    vTaskDelay(pdMS_TO_TICKS(DELAY_MS));

    err = read_register(handle, CID_SEN0482_DIR16, &raw);
    if (err == ESP_OK) {
      wind_dir_code = raw;
      const char *dir = (raw < 16) ? dir16_str[raw] : "???";
      ESP_LOGI(TAG, "[SEN0482] Direction   : %s (index %u)", dir,
               wind_dir_code);
    }
    vTaskDelay(pdMS_TO_TICKS(DELAY_MS));

    // SEN0483 : Vitesse du vent
    err = read_register(handle, CID_SEN0483_SPEED, &raw);
    if (err == ESP_OK) {
      wind_speed = raw / SPEED_SCALE;
      ESP_LOGI(TAG, "[SEN0483] Vit. vent   : %.1f m/s (%.1f km/h), %.1f knots",
               wind_speed, wind_speed * M_S_TO_KMH, wind_speed * M_S_TO_KNOT);
    }
    vTaskDelay(pdMS_TO_TICKS(DELAY_MS));

    // SEN0644 : Luminosité (uint32 sur 2 registres, /1000 -> lux)
    uint16_t lux_hi = 0, lux_lo = 0;
    esp_err_t err_hi = read_register(handle, CID_SEN0644_LUX_HI, &lux_hi);
    esp_err_t err_lo = read_register(handle, CID_SEN0644_LUX_LO, &lux_lo);
    if (err_hi == ESP_OK && err_lo == ESP_OK) {
      uint32_t lux_raw = ((uint32_t)lux_hi << 16) | lux_lo;
      lux = lux_raw / LUX_SCALE_FACTOR;
      ESP_LOGI(TAG, "[SEN0644] Luminosité  : %.3f lux", lux);
    }
    vTaskDelay(pdMS_TO_TICKS(DELAY_MS));

    // Mise à jour UI

    // Temp & Hum
    char t_buf[16], h_buf[16];
    snprintf(t_buf, sizeof(t_buf), "%.1f °C", temp);
    snprintf(h_buf, sizeof(h_buf), "%.1f %%", hum);
    lvgl_port_lock();
    lv_label_set_text(ui_TemperatureVal, t_buf);
    lv_label_set_text(ui_Temperature, t_buf);
    lv_label_set_text(ui_HumidityVal, h_buf);
    lvgl_port_unlock();

    // Wind
    char w_buf[16];
    char dir_buf[16];
    char angle_buf[16];
    snprintf(w_buf, sizeof(w_buf), "%.1f km/h", wind_speed * M_S_TO_KMH);
    snprintf(dir_buf, sizeof(dir_buf), "%s",
             (wind_dir_code >= 0 && wind_dir_code < 16)
                 ? dir16_str[wind_dir_code]
                 : "???");
    snprintf(angle_buf, sizeof(angle_buf), "%.1f °", wind_dir_angle);
    lvgl_port_lock();
    lv_label_set_text(ui_WindVal, w_buf);
    lv_label_set_text(ui_WindDirVal, dir_buf);
    lv_label_set_text(ui_WindAngleVal, angle_buf);
    lvgl_port_unlock();

    draw_wind_barb(wind_speed * M_S_TO_KNOT, wind_dir_angle);

    // Lux
    sky_cover_update_from_lux(lux);

    vTaskDelay(pdMS_TO_TICKS(DELAY_MS));
  }
}