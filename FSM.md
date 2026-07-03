# FSM list

## 1. Health FSM

Purpose: describes whether the device operates normally or has a sensor-related error.

States:

- `APP_HEALTH_OK`: device is powered and both sensors are read successfully. GPIO 25 blue LED blinks at 1 Hz.
- `APP_HEALTH_ERROR`: at least one sensor read or initialization failed. GPIO 27 red LED blinks at 4 Hz.

Transitions:

- `OK -> ERROR`: DHT22 or BH1750 read failed, or BH1750 initialization failed.
- `ERROR -> OK`: a full measurement cycle completed successfully for both sensors.

Implementation:

- Header: `main/app_state.h`
- Source: `main/app_state.c`
- Transition API: `app_state_report_measurement_result()`

## 2. Measurement FSM

Purpose: describes whether the application is currently performing a sensor measurement cycle.

States:

- `APP_MEASUREMENT_IDLE`: no active sensor polling cycle.
- `APP_MEASUREMENT_ACTIVE`: DHT22 and BH1750 are being read. GPIO 26 green LED blinks at 2 Hz.

Transitions:

- `IDLE -> ACTIVE`: `measurement_task` starts a sensor polling cycle.
- `ACTIVE -> IDLE`: `measurement_task` finishes the DHT22/BH1750 polling cycle.

Implementation:

- Header: `main/app_state.h`
- Source: `main/app_state.c`
- Transition API: `app_state_set_measurement_active()`

## 3. Indicator FSMs

Purpose: each LED has a small two-state blinking machine controlled by the health and measurement FSMs.

States:

- `OFF`: LED is disabled by the current application state.
- `TOGGLE`: LED periodically changes level with its configured half-period.

Instances:

- Blue indicator: GPIO 25, half-period 500 ms, active while `APP_HEALTH_OK`.
- Green indicator: GPIO 26, half-period 250 ms, active while `APP_MEASUREMENT_ACTIVE`.
- Red indicator: GPIO 27, half-period 125 ms, active while `APP_HEALTH_ERROR`.

Implementation:

- Task: `indicator_task` in `main/main.c`
- Configuration: `INDICATOR_CONFIGS` in `main/app_state.c`
