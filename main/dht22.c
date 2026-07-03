#include "dht22.h"

#include <stdint.h>

#include "board.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"

#define DHT22_START_LOW_US 18000
#define DHT22_IDLE_TIMEOUT_US 1000
#define DHT22_RESPONSE_TIMEOUT_US 1000
#define DHT22_BIT_TIMEOUT_US 200
#define DHT22_ONE_THRESHOLD_US 40

static const char *TAG = "dht22";

static esp_err_t wait_for_level(int level, uint32_t timeout_us)
{
    int64_t start = esp_timer_get_time();

    while (gpio_get_level(DHT22_DATA_GPIO) != level) {
        if ((esp_timer_get_time() - start) > timeout_us) {
            return ESP_ERR_TIMEOUT;
        }
    }

    return ESP_OK;
}

static void set_line_output_low(void)
{
    gpio_set_direction(DHT22_DATA_GPIO, GPIO_MODE_OUTPUT_OD);
    gpio_set_level(DHT22_DATA_GPIO, 0);
}

static void release_line(void)
{
    gpio_set_level(DHT22_DATA_GPIO, 1);
    gpio_set_direction(DHT22_DATA_GPIO, GPIO_MODE_INPUT);
}

void dht22_init(void)
{
    gpio_set_pull_mode(DHT22_DATA_GPIO, GPIO_PULLUP_ONLY);
    release_line();
}

int dht22_get_data_level(void)
{
    return gpio_get_level(DHT22_DATA_GPIO);
}

esp_err_t dht22_read(dht22_measurement_t *measurement)
{
    uint8_t data[5] = {0};

    if (measurement == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    release_line();
    if (wait_for_level(1, DHT22_IDLE_TIMEOUT_US) != ESP_OK) {
        ESP_LOGW(TAG, "DATA line is low before start signal");
        return ESP_ERR_INVALID_STATE;
    }

    set_line_output_low();
    esp_rom_delay_us(DHT22_START_LOW_US);
    release_line();

    if (wait_for_level(0, DHT22_RESPONSE_TIMEOUT_US) != ESP_OK) {
        ESP_LOGW(TAG, "No response low pulse from sensor");
        return ESP_ERR_TIMEOUT;
    }

    if (wait_for_level(1, DHT22_RESPONSE_TIMEOUT_US) != ESP_OK) {
        ESP_LOGW(TAG, "Sensor response low pulse is too long");
        return ESP_ERR_TIMEOUT;
    }

    if (wait_for_level(0, DHT22_RESPONSE_TIMEOUT_US) != ESP_OK) {
        ESP_LOGW(TAG, "Sensor response high pulse is too long");
        return ESP_ERR_TIMEOUT;
    }

    for (uint8_t bit = 0; bit < 40; bit++) {
        if (wait_for_level(1, DHT22_BIT_TIMEOUT_US) != ESP_OK) {
            ESP_LOGW(TAG, "Timeout waiting bit %u high pulse", bit);
            return ESP_ERR_TIMEOUT;
        }

        int64_t high_start = esp_timer_get_time();

        if (wait_for_level(0, DHT22_BIT_TIMEOUT_US) != ESP_OK) {
            ESP_LOGW(TAG, "Timeout waiting bit %u low pulse", bit);
            return ESP_ERR_TIMEOUT;
        }

        if ((esp_timer_get_time() - high_start) > DHT22_ONE_THRESHOLD_US) {
            data[bit / 8] |= (uint8_t)(1U << (7U - (bit % 8U)));
        }
    }

    uint8_t checksum = (uint8_t)(data[0] + data[1] + data[2] + data[3]);
    if (checksum != data[4]) {
        return ESP_ERR_INVALID_CRC;
    }

    uint16_t humidity_raw = ((uint16_t)data[0] << 8) | data[1];
    uint16_t temperature_raw = ((uint16_t)(data[2] & 0x7F) << 8) | data[3];

    measurement->humidity_percent = humidity_raw / 10.0f;
    measurement->temperature_c = temperature_raw / 10.0f;
    if ((data[2] & 0x80) != 0) {
        measurement->temperature_c = -measurement->temperature_c;
    }
    measurement->timestamp_us = esp_timer_get_time();

    return ESP_OK;
}
