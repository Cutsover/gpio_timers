#pragma once

#include <stdbool.h>

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

typedef enum {
    APP_STATE_STARTUP = 0,
    APP_STATE_WAITING_CONNECTION,
    APP_STATE_ERROR,
} app_state_t;

typedef struct {
    app_state_t state;
    gpio_num_t gpio;
    TickType_t blink_period;
    const char *name;
} state_config_t;

bool app_state_init(void);
const state_config_t *app_state_get_config(void);
void app_state_set_blink_task(TaskHandle_t task_handle);
void app_state_apply(app_state_t next_state);
bool app_state_toggle_led(void);
