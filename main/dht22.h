#pragma once

#include "esp_err.h"
#include "sensor_types.h"

void dht22_init(void);
int dht22_get_data_level(void);
esp_err_t dht22_read(dht22_measurement_t *measurement);
