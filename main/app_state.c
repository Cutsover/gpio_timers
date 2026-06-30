#include "app_state.h"

#include "board.h"
#include "esp_log.h"
#include "freertos/semphr.h"

static const char *TAG = "app_state";

static const state_config_t STATE_CONFIGS[] = {
    [APP_STATE_STARTUP] = {
        .state = APP_STATE_STARTUP,
        .gpio = LED_BLUE_GPIO,
        .blink_period = pdMS_TO_TICKS(500),
        .name = "startup",
    },
    [APP_STATE_WAITING_CONNECTION] = {
        .state = APP_STATE_WAITING_CONNECTION,
        .gpio = LED_GREEN_GPIO,
        .blink_period = pdMS_TO_TICKS(250),
        .name = "waiting_connection",
    },
    [APP_STATE_ERROR] = {
        .state = APP_STATE_ERROR,
        .gpio = LED_RED_GPIO,
        .blink_period = pdMS_TO_TICKS(125),
        .name = "error",
    },
};

static SemaphoreHandle_t state_mutex;
static TaskHandle_t blink_task_handle;
static app_state_t current_state = APP_STATE_STARTUP;
static bool led_level;

static const state_config_t *get_state_config(app_state_t state)
{
    return &STATE_CONFIGS[state];
}

bool app_state_init(void)
{
    state_mutex = xSemaphoreCreateMutex();
    return state_mutex != NULL;
}

const state_config_t *app_state_get_config(void)
{
    const state_config_t *config;

    xSemaphoreTake(state_mutex, portMAX_DELAY);
    config = get_state_config(current_state);
    xSemaphoreGive(state_mutex);

    return config;
}

void app_state_set_blink_task(TaskHandle_t task_handle)
{
    blink_task_handle = task_handle;
}

void app_state_apply(app_state_t next_state)
{
    const state_config_t *config = get_state_config(next_state);

    xSemaphoreTake(state_mutex, portMAX_DELAY);
    current_state = next_state;
    led_level = false;
    board_leds_off();
    xSemaphoreGive(state_mutex);

    if (blink_task_handle != NULL) {
        xTaskNotifyGive(blink_task_handle);
    }

    ESP_LOGI(TAG, "State changed to %s", config->name);
}

bool app_state_toggle_led(void)
{
    bool next_led_level;
    const state_config_t *config;

    xSemaphoreTake(state_mutex, portMAX_DELAY);
    config = get_state_config(current_state);
    led_level = !led_level;
    next_led_level = led_level;

    board_leds_off();
    board_led_set(config->gpio, next_led_level);
    xSemaphoreGive(state_mutex);

    return next_led_level;
}
