#include <stddef.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soc/gpio_reg.h"

typedef struct {
  uint32_t mask;
  uint32_t hold_ms;
} chase_step_t;

static const uint8_t k_leds[] = {4U, 5U, 18U};

static uint32_t leds_all_mask(void) {
  uint32_t mask = 0U;
  for (size_t i = 0; i < sizeof(k_leds) / sizeof(k_leds[0]); ++i) {
    mask |= UINT32_C(1) << k_leds[i];
  }
  return mask;
}

static void leds_apply_mask(uint32_t all_mask, uint32_t active_mask) {
  const uint32_t clear_mask = all_mask & ~active_mask;
  if (clear_mask != 0U) {
    REG_WRITE(GPIO_OUT_W1TC_REG, clear_mask);
  }
  if (active_mask != 0U) {
    REG_WRITE(GPIO_OUT_W1TS_REG, active_mask);
  }
}

void app_main(void) {
  const uint32_t all_mask = leds_all_mask();
  const gpio_config_t cfg = {
      .pin_bit_mask = all_mask,
      .mode = GPIO_MODE_OUTPUT,
      .pull_up_en = GPIO_PULLUP_DISABLE,
      .pull_down_en = GPIO_PULLDOWN_DISABLE,
      .intr_type = GPIO_INTR_DISABLE,
  };
  (void)gpio_config(&cfg);

  const chase_step_t steps[] = {
      {.mask = UINT32_C(1) << 4U, .hold_ms = 120U},
      {.mask = UINT32_C(1) << 5U, .hold_ms = 120U},
      {.mask = UINT32_C(1) << 18U, .hold_ms = 450U},
      {.mask = 0U, .hold_ms = 180U},
  };
  const size_t step_count = sizeof(steps) / sizeof(steps[0]);
  size_t step_idx = 0U;

  while (1) {
    const chase_step_t step = steps[step_idx];
    leds_apply_mask(all_mask, step.mask);
    vTaskDelay(pdMS_TO_TICKS(step.hold_ms));
    step_idx = (step_idx + 1U) % step_count;
  }
}
