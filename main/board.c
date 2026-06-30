#include "board.h"

#include "esp_err.h"

void board_gpio_init(void)
{
    gpio_config_t led_config = {
        .pin_bit_mask = (1ULL << LED_BLUE_GPIO) | (1ULL << LED_GREEN_GPIO) | (1ULL << LED_RED_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&led_config));

    gpio_config_t button_config = {
        .pin_bit_mask = (1ULL << BOOT_BUTTON_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&button_config));

    board_leds_off();
}

void board_leds_off(void)
{
    gpio_set_level(LED_BLUE_GPIO, 0);
    gpio_set_level(LED_GREEN_GPIO, 0);
    gpio_set_level(LED_RED_GPIO, 0);
}

void board_led_set(gpio_num_t gpio, bool enabled)
{
    gpio_set_level(gpio, enabled ? 1 : 0);
}

uint8_t board_boot_button_level(void)
{
    return (uint8_t)gpio_get_level(BOOT_BUTTON_GPIO);
}
