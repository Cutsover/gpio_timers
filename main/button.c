#include "button.h"

#include <stdint.h>

#include "app_state.h"
#include "board.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define BUTTON_DEBOUNCE_MS 40
#define MULTICLICK_WINDOW_MS 800

static uint8_t stable_button_level = 1;
static uint8_t last_raw_button_level = 1;
static TickType_t last_raw_change_tick;
static uint8_t click_count;
static TickType_t first_click_tick;

static void handle_button_press(TickType_t now)
{
    if (click_count == 0 || (now - first_click_tick) > pdMS_TO_TICKS(MULTICLICK_WINDOW_MS)) {
        click_count = 0;
        first_click_tick = now;
    }

    click_count++;

    if (click_count == 1) {
        app_state_apply(APP_STATE_WAITING_CONNECTION);
        return;
    }

    if (click_count >= 3) {
        app_state_apply(APP_STATE_ERROR);
        click_count = 0;
    }
}

void button_init(void)
{
    last_raw_button_level = board_boot_button_level();
    stable_button_level = last_raw_button_level;
    last_raw_change_tick = xTaskGetTickCount();
}

void button_process(void)
{
    TickType_t now = xTaskGetTickCount();
    uint8_t raw_level = board_boot_button_level();

    if (raw_level != last_raw_button_level) {
        last_raw_button_level = raw_level;
        last_raw_change_tick = now;
    }

    if ((now - last_raw_change_tick) < pdMS_TO_TICKS(BUTTON_DEBOUNCE_MS)) {
        return;
    }

    if (stable_button_level != raw_level) {
        stable_button_level = raw_level;

        if (stable_button_level == 0) {
            handle_button_press(now);
        }
    }

    if (click_count > 0 && (now - first_click_tick) > pdMS_TO_TICKS(MULTICLICK_WINDOW_MS)) {
        click_count = 0;
    }
}
