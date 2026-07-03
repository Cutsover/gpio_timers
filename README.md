# Sensors

ESP-IDF 5.5.4 project for ESP32 based on `gpio_timers`. The project replaces button-driven mock states with real device states from sensor polling.

## Hardware

- GPIO 25: blue LED, blinks at 1 Hz while the device is powered and works normally.
- GPIO 26: green LED, blinks at 2 Hz while a sensor measurement cycle is active.
- GPIO 27: red LED, blinks at 4 Hz while the device is in an error state.
- GPIO 33: DHT22 data input.
- GPIO 22: BH1750 SCL.
- GPIO 21: BH1750 SDA.

## Behavior

- DHT22 measurements are sent to a normal FreeRTOS queue and printed in the monitor.
- BH1750 measurements are read through the ESP-IDF 5.x `driver/i2c_master.h` API, sent to a length-1 FreeRTOS queue with `xQueueOverwrite`, and printed in the monitor.
- If any sensor read fails, the health FSM enters `APP_HEALTH_ERROR`.
- After a successful full measurement cycle, the health FSM returns to `APP_HEALTH_OK`.

## Project structure

- `main/main.c`: application entry point, FreeRTOS tasks, queues, monitor output.
- `main/app_state.c`: health FSM, measurement FSM, LED indicator state.
- `main/board.c`: ESP32 GPIO configuration and board-level helpers.
- `main/dht22.c`: DHT22 one-wire timing reader.
- `main/bh1750.c`: BH1750 I2C reader.
- `main/sensor_types.h`: shared measurement structures.
- `FSM.md`: list of finite state machines used in the project.
- `prompt.txt`: original task prompt.

## Build

```bash
idf.py set-target esp32
idf.py build
idf.py -p PORT flash monitor
```

On Windows, run these commands from an ESP-IDF 5.5.4 environment shell or activate ESP-IDF before building so that `idf.py` is available in `PATH`.
