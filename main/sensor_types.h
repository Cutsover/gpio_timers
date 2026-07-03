#pragma once

#include <stdint.h>

typedef struct {
    float temperature_c;
    float humidity_percent;
    int64_t timestamp_us;
} dht22_measurement_t;

typedef struct {
    float lux;
    int64_t timestamp_us;
} bh1750_measurement_t;
