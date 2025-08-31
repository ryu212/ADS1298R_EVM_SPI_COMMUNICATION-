#include "spi.h"
#define TAG  "ADS1298"

spi_device_handle_t ads1298_handle;

void init_control_pins(void)
{
    // RESET + PWDN = active-low => pull-up
    gpio_config_t io_conf_up = {
        .pin_bit_mask = (1ULL<<PIN_NUM_RST) | (1ULL<<PIN_NUM_PWDN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf_up);

    // START = active-high => pull-down
    gpio_config_t io_conf_down = {
        .pin_bit_mask = (1ULL<<PIN_NUM_START),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf_down);

    // DRDY = input, interrupt on falling edge
    gpio_config_t io_conf_in = {
        .pin_bit_mask = (1ULL<<PIN_NUM_DRDY),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE
    };
    gpio_config(&io_conf_in);

    // Khởi tạo trạng thái mặc định
    gpio_set_level(PIN_NUM_RST, 1);     // giữ reset = HIGH (chip chạy)
    gpio_set_level(PIN_NUM_PWDN, 1);    // giữ power on
    gpio_set_level(PIN_NUM_START, 0);   // chưa start convert

    ESP_LOGI(TAG, "Control pins configured: RST, PWDN, START, DRDY");
}

void init_spi(void)
{
    init_control_pins();
    esp_err_t ret;

    // --- 1. Config SPI bus ---
    spi_bus_config_t buscfg = {
        .miso_io_num = PIN_NUM_MISO,
        .mosi_io_num = PIN_NUM_MOSI,
        .sclk_io_num = PIN_NUM_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 0   // dùng mặc định
    };

    ret = spi_bus_initialize(HSPI_HOST, &buscfg, SPI_DMA_CH_AUTO);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to init SPI bus: %s", esp_err_to_name(ret));
        return;
    }

    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = 100000,           // 1 MHz test trước
        .mode = 1,                           // CPOL=0, CPHA=1
        .spics_io_num = PIN_NUM_CS,          // CS pin
        .queue_size = 4,
        //.flags = SPI_DEVICE_HALFDUPLEX
    };

    ret = spi_bus_add_device(HSPI_HOST, &devcfg, &ads1298_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to add ADS1298 device: %s", esp_err_to_name(ret));
        return;
    }
}

// --- Ghi data ra ADS1298 ---
void spi_write(uint8_t* data, int len)
{
    spi_transaction_t t;
    memset(&t, 0, sizeof(t));
    t.length = len * 8;
    t.tx_buffer = data;
    t.rx_buffer = NULL;
    esp_err_t ret = spi_device_transmit(ads1298_handle, &t);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SPI write failed: %s", esp_err_to_name(ret));
    }
}

// --- Đọc data từ ADS1298 ---
uint8_t* spi_read(int len)
{
    if (len > 256) len = 256;     // tránh overflow

    uint8_t *tx_dummy = calloc(len, 1);
    uint8_t *rx_buf = malloc(len);

    spi_transaction_t t;
    memset(&t, 0, sizeof(t));
    t.length = len * 8;
    t.tx_buffer = tx_dummy;
    t.rx_buffer = rx_buf;

    esp_err_t ret = spi_device_transmit(ads1298_handle, &t);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SPI read failed: %s", esp_err_to_name(ret));
        free(tx_dummy);
        free(rx_buf);
        return NULL;
    }
    free(tx_dummy);

    return rx_buf;
}
