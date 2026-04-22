/*
 * Modbus RTU Master — ESP32-C6 Feather + HW-519 + DFRobot SEN0644 Light Sensor
 */

#include "light_sensor.h"
#include "board_config.h"
#include "sky_cover.h"

#include <inttypes.h>
#include <string.h>

#include "driver/uart.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "mbcontroller.h"

static const char *TAG = "LIGHT_SENSOR";

// SEN0644 register addresses
#define REG_LUX_HIGH    2   // High 16 bits of illuminance
#define REG_LUX_LOW     3   // Low  16 bits of illuminance

// Polling interval
#define POLL_INTERVAL_MS    100

// Raw lux value is scaled by 1000 by the sensor
#define LUX_SCALE_FACTOR    1000.0

// Parameter storage
typedef struct {
    uint16_t lux_high;
    uint16_t lux_low;
} light_reg_params_t;

static light_reg_params_t light_reg_params = {0};

// CID enumeration
typedef enum {
    CID_LUX_HIGH = 0,
    CID_LUX_LOW,
    CID_COUNT,
} light_cid_t;

// Parameter descriptor table
static const mb_parameter_descriptor_t device_parameters[] = {
    {
        .cid            = CID_LUX_HIGH,
        .param_key      = "Lux_High",
        .param_units    = "raw",
        .mb_slave_addr  = MB_SLAVE_ADDR,
        .mb_param_type  = MB_PARAM_HOLDING,
        .mb_reg_start   = REG_LUX_HIGH,
        .mb_size        = 1,
        .param_offset   = offsetof(light_reg_params_t, lux_high),
        .param_type     = PARAM_TYPE_U16,
        .param_size     = 2,
        .param_opts     = {{0, 0xFFFF, 0}},
        .access         = PAR_PERMS_READ,
    },
    {
        .cid            = CID_LUX_LOW,
        .param_key      = "Lux_Low",
        .param_units    = "raw",
        .mb_slave_addr  = MB_SLAVE_ADDR,
        .mb_param_type  = MB_PARAM_HOLDING,
        .mb_reg_start   = REG_LUX_LOW,
        .mb_size        = 1,
        .param_offset   = offsetof(light_reg_params_t, lux_low),
        .param_type     = PARAM_TYPE_U16,
        .param_size     = 2,
        .param_opts     = {{0, 0xFFFF, 0}},
        .access         = PAR_PERMS_READ,
    },
};

static const uint16_t num_device_parameters =
    sizeof(device_parameters) / sizeof(device_parameters[0]);

static void *master_handle = NULL;

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

esp_err_t master_init(void)
{
    mb_communication_info_t comm = {
        .ser_opts.port             = MB_UART_PORT,
        .ser_opts.mode             = MB_RTU,
        .ser_opts.baudrate         = MB_UART_BAUD,
        .ser_opts.parity           = MB_PARITY_NONE,
        .ser_opts.data_bits        = UART_DATA_8_BITS,
        .ser_opts.stop_bits        = UART_STOP_BITS_1,
        .ser_opts.uid              = 0,
        .ser_opts.response_tout_ms = 1000,
    };

    esp_err_t err = mbc_master_create_serial(&comm, &master_handle);
    if (err != ESP_OK || master_handle == NULL) {
        ESP_LOGE(TAG, "Modbus controller init failed (0x%x)", (int)err);
        return ESP_FAIL;
    }

    // HW-519 handles RE/DE automatically — no RTS pin needed.
    err = uart_set_pin(MB_UART_PORT,
                       MB_UART_TXD_PIN, MB_UART_RXD_PIN,
                       UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "uart_set_pin failed (0x%x)", (int)err);
        return err;
    }

    // RS-485 half-duplex mode (hardware flow control disabled; HW-519 is auto).
    err = uart_set_mode(MB_UART_PORT, UART_MODE_RS485_HALF_DUPLEX);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "uart_set_mode failed (0x%x)", (int)err);
        return err;
    }

    err = mbc_master_set_descriptor(master_handle, device_parameters,
                                    num_device_parameters);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "set_descriptor failed (0x%x)", (int)err);
        return err;
    }

    err = mbc_master_start(master_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "mbc_master_start failed (0x%x)", (int)err);
        return err;
    }

    ESP_LOGI(TAG, "Modbus master initialized (UART%d, TX=%d, RX=%d, %d baud)",
             MB_UART_PORT, MB_UART_TXD_PIN, MB_UART_RXD_PIN, MB_UART_BAUD);
    return ESP_OK;
}

void light_sensor_task(void *arg)
{
    uint8_t type = 0;
    esp_err_t err;

    while (1) {
        double lux = -1.0;
        err = mbc_master_get_parameter(master_handle, CID_LUX_HIGH,
                                       (uint8_t *)&light_reg_params.lux_high, &type);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Read Lux_High failed: 0x%x (%s)", (int)err, esp_err_to_name(err));
            sky_cover_update_from_lux(lux);
            vTaskDelay(pdMS_TO_TICKS(POLL_INTERVAL_MS));
            continue;
        }

        err = mbc_master_get_parameter(master_handle, CID_LUX_LOW,
                                       (uint8_t *)&light_reg_params.lux_low, &type);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Read Lux_Low failed: 0x%x (%s)", (int)err, esp_err_to_name(err));
            sky_cover_update_from_lux(lux);
            vTaskDelay(pdMS_TO_TICKS(POLL_INTERVAL_MS));
            continue;
        }

        // Combine both 16-bit halves into a 32-bit raw value, then scale.
        uint32_t raw_lux = ((uint32_t)light_reg_params.lux_high << 16)
                         | (uint32_t)light_reg_params.lux_low;
        lux = raw_lux / LUX_SCALE_FACTOR;

        ESP_LOGI(TAG, "Illuminance: %.3f Lux  (raw=0x%08" PRIx32 ")", lux, raw_lux);

        sky_cover_update_from_lux(lux);

        vTaskDelay(pdMS_TO_TICKS(POLL_INTERVAL_MS));
    }
}
