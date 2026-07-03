#include "bh1750.h"

#include <stdbool.h>
#include <stdint.h>

#include "board.h"
#include "driver/i2c_master.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define BH1750_I2C_PORT I2C_NUM_0
#define BH1750_I2C_ADDRESS 0x23
#define BH1750_I2C_FREQ_HZ 100000
#define BH1750_POWER_ON 0x01
#define BH1750_RESET 0x07
#define BH1750_ONE_TIME_HIGH_RES_MODE 0x20
#define BH1750_MEASUREMENT_TIME_MS 180
#define BH1750_I2C_TIMEOUT_MS 100

static i2c_master_bus_handle_t i2c_bus_handle;
static i2c_master_dev_handle_t bh1750_device_handle;

static void release_i2c_resources(void)
{
    if (bh1750_device_handle != NULL) {
        i2c_master_bus_rm_device(bh1750_device_handle);
        bh1750_device_handle = NULL;
    }

    if (i2c_bus_handle != NULL) {
        i2c_del_master_bus(i2c_bus_handle);
        i2c_bus_handle = NULL;
    }
}

static esp_err_t write_command(uint8_t command)
{
    if (bh1750_device_handle == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    return i2c_master_transmit(bh1750_device_handle,
                               &command,
                               sizeof(command),
                               BH1750_I2C_TIMEOUT_MS);
}

esp_err_t bh1750_init(void)
{
    if (bh1750_device_handle != NULL) {
        return ESP_OK;
    }

    i2c_master_bus_config_t bus_config = {
        .i2c_port = BH1750_I2C_PORT,
        .sda_io_num = BH1750_I2C_SDA_GPIO,
        .scl_io_num = BH1750_I2C_SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    esp_err_t err = i2c_new_master_bus(&bus_config, &i2c_bus_handle);
    if (err != ESP_OK) {
        return err;
    }

    i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = BH1750_I2C_ADDRESS,
        .scl_speed_hz = BH1750_I2C_FREQ_HZ,
    };

    err = i2c_master_bus_add_device(i2c_bus_handle, &device_config, &bh1750_device_handle);
    if (err != ESP_OK) {
        release_i2c_resources();
        return err;
    }

    err = write_command(BH1750_POWER_ON);
    if (err != ESP_OK) {
        release_i2c_resources();
        return err;
    }

    err = write_command(BH1750_RESET);
    if (err != ESP_OK) {
        release_i2c_resources();
    }

    return err;
}

esp_err_t bh1750_read_lux(bh1750_measurement_t *measurement)
{
    uint8_t raw_data[2] = {0};

    if (measurement == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t err = write_command(BH1750_ONE_TIME_HIGH_RES_MODE);
    if (err != ESP_OK) {
        return err;
    }

    vTaskDelay(pdMS_TO_TICKS(BH1750_MEASUREMENT_TIME_MS));

    if (bh1750_device_handle == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    err = i2c_master_receive(bh1750_device_handle,
                             raw_data,
                             sizeof(raw_data),
                             BH1750_I2C_TIMEOUT_MS);
    if (err != ESP_OK) {
        return err;
    }

    uint16_t raw_lux = ((uint16_t)raw_data[0] << 8) | raw_data[1];
    measurement->lux = raw_lux / 1.2f;
    measurement->timestamp_us = esp_timer_get_time();

    return ESP_OK;
}
