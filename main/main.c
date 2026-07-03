#include "app_state.h"
#include "bh1750.h"
#include "board.h"
#include "dht22.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "sensor_types.h"

#include <stdbool.h>
#include <stdio.h>

#define DHT22_QUEUE_LENGTH 8
#define DHT22_POWER_UP_DELAY_MS 2000
#define MEASUREMENT_PERIOD_MS 2000
#define MIN_MEASUREMENT_ACTIVE_MS 500
#define MONITOR_POLL_MS 500

static const char *TAG = "sensors";

static QueueHandle_t dht22_queue;
static QueueHandle_t bh1750_queue;

typedef struct {
    app_indicator_t indicator;
} indicator_task_arg_t;

static indicator_task_arg_t indicator_task_args[APP_INDICATOR_COUNT] = {
    {.indicator = APP_INDICATOR_BLUE},
    {.indicator = APP_INDICATOR_GREEN},
    {.indicator = APP_INDICATOR_RED},
};

static void indicator_task(void *arg)
{
    const indicator_task_arg_t *task_arg = (const indicator_task_arg_t *)arg;
    const indicator_config_t *config = app_state_get_indicator_config(task_arg->indicator);

    while (true) {
        if (app_state_indicator_enabled(task_arg->indicator)) {
            app_state_toggle_indicator(task_arg->indicator);
            ulTaskNotifyTake(pdTRUE, config->blink_half_period);
        } else {
            app_state_toggle_indicator(task_arg->indicator);
            ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100));
        }
    }
}

static void measurement_task(void *arg)
{
    (void)arg;

    vTaskDelay(pdMS_TO_TICKS(DHT22_POWER_UP_DELAY_MS));
    ESP_LOGI(TAG, "DHT22 DATA idle level before first read: %d", dht22_get_data_level());

    while (true) {
        dht22_measurement_t dht22_measurement;
        bh1750_measurement_t bh1750_measurement;
        bool measurement_ok = true;
        TickType_t measurement_start = xTaskGetTickCount();

        app_state_set_measurement_active(true);

        esp_err_t dht22_err = dht22_read(&dht22_measurement);
        if (dht22_err == ESP_OK) {
            if (xQueueSend(dht22_queue, &dht22_measurement, 0) != pdTRUE) {
                ESP_LOGW(TAG, "DHT22 queue is full, measurement skipped");
            }
        } else {
            measurement_ok = false;
            ESP_LOGE(TAG, "DHT22 read failed: %s", esp_err_to_name(dht22_err));
        }

        esp_err_t bh1750_err = bh1750_read_lux(&bh1750_measurement);
        if (bh1750_err == ESP_OK) {
            xQueueOverwrite(bh1750_queue, &bh1750_measurement);
        } else {
            measurement_ok = false;
            ESP_LOGE(TAG, "BH1750 read failed: %s", esp_err_to_name(bh1750_err));
        }

        app_state_report_measurement_result(measurement_ok);

        TickType_t elapsed = xTaskGetTickCount() - measurement_start;
        TickType_t min_active_ticks = pdMS_TO_TICKS(MIN_MEASUREMENT_ACTIVE_MS);
        if (elapsed < min_active_ticks) {
            vTaskDelay(min_active_ticks - elapsed);
        }

        app_state_set_measurement_active(false);

        vTaskDelay(pdMS_TO_TICKS(MEASUREMENT_PERIOD_MS));
    }
}

static void monitor_task(void *arg)
{
    (void)arg;

    while (true) {
        dht22_measurement_t dht22_measurement;
        bh1750_measurement_t bh1750_measurement;

        while (xQueueReceive(dht22_queue, &dht22_measurement, 0) == pdTRUE) {
            ESP_LOGI(TAG,
                     "DHT22: temperature=%.1f C, humidity=%.1f %%",
                     dht22_measurement.temperature_c,
                     dht22_measurement.humidity_percent);
        }

        if (xQueueReceive(bh1750_queue, &bh1750_measurement, 0) == pdTRUE) {
            ESP_LOGI(TAG, "BH1750: illuminance=%.1f lx", bh1750_measurement.lux);
        }

        vTaskDelay(pdMS_TO_TICKS(MONITOR_POLL_MS));
    }
}

static bool create_indicator_tasks(void)
{
    for (app_indicator_t indicator = APP_INDICATOR_BLUE; indicator < APP_INDICATOR_COUNT; indicator++) {
        const indicator_config_t *config = app_state_get_indicator_config(indicator);
        TaskHandle_t task_handle = NULL;
        char task_name[16];

        snprintf(task_name, sizeof(task_name), "%s_led", config->name);

        BaseType_t created = xTaskCreate(indicator_task,
                                         task_name,
                                         2048,
                                         &indicator_task_args[indicator],
                                         5,
                                         &task_handle);
        if (created != pdPASS) {
            ESP_LOGE(TAG, "Failed to create %s task", task_name);
            return false;
        }

        app_state_set_indicator_task(indicator, task_handle);
    }

    return true;
}

void app_main(void)
{
    board_gpio_init();

    if (!app_state_init()) {
        ESP_LOGE(TAG, "Failed to create app state mutex");
        return;
    }

    dht22_queue = xQueueCreate(DHT22_QUEUE_LENGTH, sizeof(dht22_measurement_t));
    bh1750_queue = xQueueCreate(1, sizeof(bh1750_measurement_t));
    if (dht22_queue == NULL || bh1750_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create sensor queues");
        return;
    }

    dht22_init();

    esp_err_t bh1750_err = bh1750_init();
    if (bh1750_err != ESP_OK) {
        app_state_report_measurement_result(false);
        ESP_LOGE(TAG, "BH1750 init failed: %s", esp_err_to_name(bh1750_err));
    }

    if (!create_indicator_tasks()) {
        return;
    }

    if (xTaskCreate(measurement_task, "measurement_task", 4096, NULL, 6, NULL) != pdPASS) {
        ESP_LOGE(TAG, "Failed to create measurement task");
        return;
    }

    if (xTaskCreate(monitor_task, "monitor_task", 3072, NULL, 4, NULL) != pdPASS) {
        ESP_LOGE(TAG, "Failed to create monitor task");
        return;
    }

    ESP_LOGI(TAG, "Sensors project started");
}
