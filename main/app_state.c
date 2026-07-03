#include "app_state.h"

#include "board.h"
#include "esp_log.h"
#include "freertos/semphr.h"

static const char *TAG = "app_state";

static const indicator_config_t INDICATOR_CONFIGS[APP_INDICATOR_COUNT] = {
    [APP_INDICATOR_BLUE] = {
        .indicator = APP_INDICATOR_BLUE,
        .gpio = LED_BLUE_GPIO,
        .blink_half_period = pdMS_TO_TICKS(500),
        .name = "normal_operation",
    },
    [APP_INDICATOR_GREEN] = {
        .indicator = APP_INDICATOR_GREEN,
        .gpio = LED_GREEN_GPIO,
        .blink_half_period = pdMS_TO_TICKS(250),
        .name = "measurement_active",
    },
    [APP_INDICATOR_RED] = {
        .indicator = APP_INDICATOR_RED,
        .gpio = LED_RED_GPIO,
        .blink_half_period = pdMS_TO_TICKS(125),
        .name = "error",
    },
};

static SemaphoreHandle_t state_mutex;
static TaskHandle_t indicator_task_handles[APP_INDICATOR_COUNT];
static app_health_state_t health_state = APP_HEALTH_OK;
static app_measurement_state_t measurement_state = APP_MEASUREMENT_IDLE;
static bool led_levels[APP_INDICATOR_COUNT];

static void notify_indicator_tasks(void)
{
    for (app_indicator_t indicator = APP_INDICATOR_BLUE; indicator < APP_INDICATOR_COUNT; indicator++) {
        if (indicator_task_handles[indicator] != NULL) {
            xTaskNotifyGive(indicator_task_handles[indicator]);
        }
    }
}

static bool indicator_enabled_locked(app_indicator_t indicator)
{
    switch (indicator) {
    case APP_INDICATOR_BLUE:
        return health_state == APP_HEALTH_OK;
    case APP_INDICATOR_GREEN:
        return measurement_state == APP_MEASUREMENT_ACTIVE;
    case APP_INDICATOR_RED:
        return health_state == APP_HEALTH_ERROR;
    default:
        return false;
    }
}

bool app_state_init(void)
{
    state_mutex = xSemaphoreCreateMutex();
    return state_mutex != NULL;
}

const indicator_config_t *app_state_get_indicator_config(app_indicator_t indicator)
{
    if (indicator >= APP_INDICATOR_COUNT) {
        return NULL;
    }

    return &INDICATOR_CONFIGS[indicator];
}

void app_state_set_indicator_task(app_indicator_t indicator, TaskHandle_t task_handle)
{
    if (indicator < APP_INDICATOR_COUNT) {
        indicator_task_handles[indicator] = task_handle;
    }
}

void app_state_set_measurement_active(bool active)
{
    app_measurement_state_t next_state = active ? APP_MEASUREMENT_ACTIVE : APP_MEASUREMENT_IDLE;
    bool changed = false;

    xSemaphoreTake(state_mutex, portMAX_DELAY);
    if (measurement_state != next_state) {
        measurement_state = next_state;
        led_levels[APP_INDICATOR_GREEN] = false;
        board_led_set(LED_GREEN_GPIO, false);
        changed = true;
    }
    xSemaphoreGive(state_mutex);

    if (changed) {
        notify_indicator_tasks();
        ESP_LOGI(TAG, "Measurement FSM -> %s", active ? "MEASURING" : "IDLE");
    }
}

void app_state_report_measurement_result(bool success)
{
    app_health_state_t next_state = success ? APP_HEALTH_OK : APP_HEALTH_ERROR;
    bool changed = false;

    xSemaphoreTake(state_mutex, portMAX_DELAY);
    if (health_state != next_state) {
        health_state = next_state;
        led_levels[APP_INDICATOR_BLUE] = false;
        led_levels[APP_INDICATOR_RED] = false;
        board_led_set(LED_BLUE_GPIO, false);
        board_led_set(LED_RED_GPIO, false);
        changed = true;
    }
    xSemaphoreGive(state_mutex);

    if (changed) {
        notify_indicator_tasks();
        ESP_LOGI(TAG, "Health FSM -> %s", success ? "OK" : "ERROR");
    }
}

bool app_state_indicator_enabled(app_indicator_t indicator)
{
    bool enabled;

    xSemaphoreTake(state_mutex, portMAX_DELAY);
    enabled = indicator_enabled_locked(indicator);
    xSemaphoreGive(state_mutex);

    return enabled;
}

bool app_state_toggle_indicator(app_indicator_t indicator)
{
    bool next_led_level = false;
    const indicator_config_t *config = app_state_get_indicator_config(indicator);

    if (config == NULL) {
        return false;
    }

    xSemaphoreTake(state_mutex, portMAX_DELAY);
    if (indicator_enabled_locked(indicator)) {
        led_levels[indicator] = !led_levels[indicator];
        next_led_level = led_levels[indicator];
    } else {
        led_levels[indicator] = false;
    }

    board_led_set(config->gpio, next_led_level);
    xSemaphoreGive(state_mutex);

    return next_led_level;
}

app_state_snapshot_t app_state_get_snapshot(void)
{
    app_state_snapshot_t snapshot;

    xSemaphoreTake(state_mutex, portMAX_DELAY);
    snapshot.health = health_state;
    snapshot.measurement = measurement_state;
    xSemaphoreGive(state_mutex);

    return snapshot;
}
