/*
 * modbus_master.c — Generic Modbus RTU master driver
 */

#include "modbus_master.h"
#include "board_config.h"

#include <string.h>

#include "driver/uart.h"
#include "esp_log.h"
#include "mbcontroller.h"

static const char *TAG = "MODBUS_MASTER";

#define MAX_TOTAL_PARAMS 32

static mb_parameter_descriptor_t s_all_params[MAX_TOTAL_PARAMS];
static uint16_t s_param_count = 0;
static bool s_started = false;
static void *s_master_handle = NULL;

esp_err_t modbus_master_init(void) {
  mb_communication_info_t comm = {
      .ser_opts.port = MB_UART_PORT,
      .ser_opts.mode = MB_RTU,
      .ser_opts.baudrate = MB_UART_BAUD,
      .ser_opts.parity = MB_PARITY_NONE,
      .ser_opts.data_bits = UART_DATA_8_BITS,
      .ser_opts.stop_bits = UART_STOP_BITS_1,
      .ser_opts.uid = 0,
      .ser_opts.response_tout_ms = 1000,
  };

  esp_err_t err = mbc_master_create_serial(&comm, &s_master_handle);
  if (err != ESP_OK || s_master_handle == NULL) {
    ESP_LOGE(TAG, "mbc_master_create_serial failed (0x%x)", (int)err);
    return ESP_FAIL;
  }

  // HW-519 handles RE/DE automatically — no RTS pin needed.
  err = uart_set_pin(MB_UART_PORT, MB_UART_TXD_PIN, MB_UART_RXD_PIN,
                     UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "uart_set_pin failed (0x%x)", (int)err);
    return err;
  }

  // RS-485 half-duplex mode (HW-519 handles auto direction switching).
  err = uart_set_mode(MB_UART_PORT, UART_MODE_RS485_HALF_DUPLEX);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "uart_set_mode failed (0x%x)", (int)err);
    return err;
  }

  ESP_LOGI(TAG, "Modbus master created (UART%d, TX=%d, RX=%d, %d baud)",
           MB_UART_PORT, MB_UART_TXD_PIN, MB_UART_RXD_PIN, MB_UART_BAUD);
  return ESP_OK;
}

esp_err_t modbus_master_register(const mb_parameter_descriptor_t *descriptors,
                                 uint16_t count) {
  if (s_started) {
    ESP_LOGE(TAG, "modbus_master_register() called after start — ignored");
    return ESP_ERR_INVALID_STATE;
  }
  if (s_param_count + count > MAX_TOTAL_PARAMS) {
    ESP_LOGE(TAG, "Descriptor table full (%d/%d) — increase MAX_TOTAL_PARAMS",
             s_param_count + count, MAX_TOTAL_PARAMS);
    return ESP_ERR_NO_MEM;
  }

  memcpy(&s_all_params[s_param_count], descriptors,
         count * sizeof(mb_parameter_descriptor_t));
  s_param_count += count;

  ESP_LOGI(TAG, "Registered %d parameter(s) (total: %d)", count, s_param_count);
  return ESP_OK;
}

esp_err_t modbus_master_start(void) {
  esp_err_t err =
      mbc_master_set_descriptor(s_master_handle, s_all_params, s_param_count);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "mbc_master_set_descriptor failed (0x%x)", (int)err);
    return err;
  }

  err = mbc_master_start(s_master_handle);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "mbc_master_start failed (0x%x)", (int)err);
    return err;
  }

  s_started = true;
  ESP_LOGI(TAG, "Modbus master started with %d parameter(s)", s_param_count);
  return ESP_OK;
}

void *modbus_master_get_handle(void) { return s_master_handle; }
