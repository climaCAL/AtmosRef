#pragma once

/**
 * @brief FreeRTOS task: poll the DHT11 and forward temperature and humidity
 * readings.
 */
void dht11_task(void *arg);
