# ESP32 Blink Lab (`esp32-blink-lab`)

An ESP-IDF (C17) lab project with multiple LED-blink variants using atomic `GPIO_OUT_W1TS_REG` / `GPIO_OUT_W1TC_REG` register writes.

## Pins & Hardware
- Target: ESP32
- Outputs: `GPIO 4`, `GPIO 5`, `GPIO 18`
- Setup: `gpio_config()`, toggling via `REG_WRITE(GPIO_OUT_W1TS_REG, ...)` and `REG_WRITE(GPIO_OUT_W1TC_REG, ...)`

## Layout
- `main/main.c` — active source file referenced by the current `build.ninja` graph.
- `main/CMakeLists.txt` — component definition and dependencies (`esp_driver_gpio`).
- `main/variants/` — variant templates:
  - `01_w1ts_w1tc.c` — synchronous baseline blink.
  - `02_mask_shift.c` — step-by-step bit shift across the pin table.
  - `03_chase_duty.c` — chase pattern with varying hold durations.
  - `04_traffic_light.c` — traffic-light sequence (yellow -> green -> yellow -> red).

## Switching Variants & Building
Copy the chosen file from `main/variants/` into `main/main.c`, then sync the changed source files to the PC that holds the existing `build/` directory (without wiping `build/`):

```bash
cp main/variants/02_mask_shift.c main/main.c

