#include <stdio.h>
#include "spi.h"

void app_main(void)
{
    init_control_pins();   // gọi hàm từ spi.c
    init_spi();            // gọi hàm từ spi.c
    gpio_set_level(PIN_NUM_PWDN, 0);
    vTaskDelay(pdMS_TO_TICKS(5));
    gpio_set_level(PIN_NUM_PWDN, 1);
    vTaskDelay(pdMS_TO_TICKS(5));
    uint8_t cmd = 0x11;    // SDATAC
    spi_write(&cmd, 1);

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(500));
        cmd = 0x20;
        spi_write(&cmd,1);
        uint8_t regID[1] = {0x03};
        spi_write(regID, 1);

        vTaskDelay(pdMS_TO_TICKS(500));
        
        uint8_t *val = spi_read(4);
        printf("ID=0x%02X, CONFIG1=0x%02X, CONFIG2=0x%02X, CONFIG3=0x%02X\n", 
        val[0], val[1], val[2], val[3]);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
