#pragma once

#include "esp_err.h"


// Initialize Modbus master
esp_err_t master_init(void);

// Light sensor reading task
void light_sensor_task(void *arg);
