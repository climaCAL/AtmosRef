#pragma once

/**
 * @file board_config.h
 * @brief Hardware pin assignments and display geometry for the ESP32-C6 Feather
 * board.
 *
 */

// Display (ILI9341 via SPI2)
#define LCD_H_RES 320
#define LCD_V_RES 480

#define LCD_HOST SPI2_HOST
#define PIN_SCLK 21
#define PIN_MOSI 22
#define PIN_MISO 23
#define PIN_DC 14
#define PIN_RST 8
#define PIN_CS 15
#define PIN_BK_LIGHT 7
#define BK_LIGHT_ON_LEVEL 1

// Touch (GT911 via I2C0)
#define I2C_PORT I2C_NUM_0
#define PIN_TP_SDA 19
#define PIN_TP_SCL 18
#define PIN_TP_RST 6
#define PIN_TP_INT 1

// NeoPixel (WS2812 via RMT)
#define NEOPIXEL_GPIO 9
#define NEOPIXEL_PWR_GPIO 20
#define NEOPIXEL_LED_COUNT 1
#define NEOPIXEL_RMT_HZ (10 * 1000 * 1000) // 10 MHz

// Modbus RTU (HW-519 RS-485 transceiver on UART1)
#define MB_UART_PORT UART_NUM_1
#define MB_UART_TXD_PIN 16
#define MB_UART_RXD_PIN 17
#define MB_UART_BAUD 9600

// Sensor Modbus addresses
#define MB_TEMP_HUM_ADDR 1   // SEN0438 (Température & Humidité)
#define MB_WIND_DIR_ADDR 2   // SEN0482 (Direction du vent)
#define MB_WIND_SPEED_ADDR 3 // SEN0483 (Vitesse du vent)
#define MB_LIGHT_ADDR 4      // SEN0644 (Luminosité)

// DHT11 (GPIO5)
#define DHT11_GPIO 3
#define SENSOR_TYPE DHT_TYPE_DHT11
