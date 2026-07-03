#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "driver/gpio.h"

#define LED_BLUE_GPIO GPIO_NUM_25
#define LED_GREEN_GPIO GPIO_NUM_26
#define LED_RED_GPIO GPIO_NUM_27
#define DHT22_DATA_GPIO GPIO_NUM_33
#define BH1750_I2C_SDA_GPIO GPIO_NUM_21
#define BH1750_I2C_SCL_GPIO GPIO_NUM_22

void board_gpio_init(void);
void board_leds_off(void);
void board_led_set(gpio_num_t gpio, bool enabled);
