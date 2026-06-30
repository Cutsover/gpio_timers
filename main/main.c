#include "app_state.h"
#include "board.h"
#include "button.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define BUTTON_POLL_MS 20

static const char *TAG = "gpio_timers";

static void blink_task(void *arg)
{
    (void)arg;

    while (true) {
        const state_config_t *config = app_state_get_config();

        app_state_toggle_led();
        ulTaskNotifyTake(pdTRUE, config->blink_period);
    }
}

static void button_task(void *arg)
{
    (void)arg;

    while (true) {
        button_process();
        vTaskDelay(pdMS_TO_TICKS(BUTTON_POLL_MS));
    }
}

void app_main(void)
{
    TaskHandle_t blink_task_handle = NULL;

    board_gpio_init();

    if (!app_state_init()) {
        ESP_LOGE(TAG, "Failed to create app state mutex");
        return;
    }

    button_init();

    BaseType_t blink_created = xTaskCreate(blink_task,
                                           "blink_task",
                                           2048,
                                           NULL,
                                           5,
                                           &blink_task_handle);
    if (blink_created != pdPASS) {
        ESP_LOGE(TAG, "Failed to create blink task");
        return;
    }

    app_state_set_blink_task(blink_task_handle);

    BaseType_t button_created = xTaskCreate(button_task,
                                            "button_task",
                                            2048,
                                            NULL,
                                            6,
                                            NULL);
    if (button_created != pdPASS) {
        ESP_LOGE(TAG, "Failed to create button task");
        return;
    }

    ESP_LOGI(TAG, "GPIO FreeRTOS tasks example started");
}
