#pragma once

#include <stdbool.h>

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

typedef enum {
    APP_HEALTH_OK = 0,
    APP_HEALTH_ERROR,
} app_health_state_t;

typedef enum {
    APP_MEASUREMENT_IDLE = 0,
    APP_MEASUREMENT_ACTIVE,
} app_measurement_state_t;

typedef enum {
    APP_INDICATOR_BLUE = 0,
    APP_INDICATOR_GREEN,
    APP_INDICATOR_RED,
    APP_INDICATOR_COUNT,
} app_indicator_t;

typedef struct {
    app_indicator_t indicator;
    gpio_num_t gpio;
    TickType_t blink_half_period;
    const char *name;
} indicator_config_t;

typedef struct {
    app_health_state_t health;
    app_measurement_state_t measurement;
} app_state_snapshot_t;

bool app_state_init(void);
const indicator_config_t *app_state_get_indicator_config(app_indicator_t indicator);
void app_state_set_indicator_task(app_indicator_t indicator, TaskHandle_t task_handle);
void app_state_set_measurement_active(bool active);
void app_state_report_measurement_result(bool success);
bool app_state_indicator_enabled(app_indicator_t indicator);
bool app_state_toggle_indicator(app_indicator_t indicator);
app_state_snapshot_t app_state_get_snapshot(void);
