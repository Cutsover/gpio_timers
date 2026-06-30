#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "driver/gpio.h"

#define LED_BLUE_GPIO GPIO_NUM_25
#define LED_GREEN_GPIO GPIO_NUM_26
#define LED_RED_GPIO GPIO_NUM_27
#define BOOT_BUTTON_GPIO GPIO_NUM_0

void board_gpio_init(void);
void board_leds_off(void);
void board_led_set(gpio_num_t gpio, bool enabled);
uint8_t board_boot_button_level(void);
