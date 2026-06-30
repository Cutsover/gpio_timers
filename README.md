# GPIO Timers

ESP-IDF project for ESP32 that simulates state transitions with LEDs and the BOOT button.

## Behavior

- GPIO 25: blue LED, startup state, blinks at 1 Hz.
- GPIO 26: green LED, waiting connection state, blinks at 2 Hz after one BOOT press.
- GPIO 27: red LED, error state, blinks at 4 Hz after three BOOT presses.
- GPIO 0: BOOT button input with internal pull-up.

Only the LED for the current state is active.

The program is split into two FreeRTOS tasks:

- `blink_task`: toggles the LED for the current state.
- `button_task`: polls BOOT, debounces it, counts presses, and switches states.

Project structure:

- `main/main.c`: application entry point and FreeRTOS task creation.
- `main/app_state.c`: state machine data and active LED switching.
- `main/button.c`: BOOT button processing and click counting.
- `main/board.c`: ESP32 GPIO configuration and board-level helpers.

## Build

```bash
idf.py set-target esp32
idf.py build
idf.py -p PORT flash monitor
```
