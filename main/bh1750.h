#pragma once

#include "esp_err.h"
#include "sensor_types.h"

esp_err_t bh1750_init(void);
esp_err_t bh1750_read_lux(bh1750_measurement_t *measurement);
