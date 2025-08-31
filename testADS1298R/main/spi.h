#ifndef SPI_H
#define SPI_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_log.h"

#define PIN_NUM_MISO 25
#define PIN_NUM_MOSI 23
#define PIN_NUM_CLK  19
#define PIN_NUM_CS   22
#define PIN_NUM_PWDN  17   
#define PIN_NUM_DRDY 21 
#define PIN_NUM_RST  18
#define PIN_NUM_START 5
void init_control_pins();
void init_spi();
void spi_write(uint8_t* data, int len);
uint8_t* spi_read(int len);


#endif 