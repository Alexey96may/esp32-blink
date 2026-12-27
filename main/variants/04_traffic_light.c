#include <stddef.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soc/gpio_reg.h"

/* Те же пины из набора: 4, 5, 18. При необходимости переназначь под реальную
 * обвязку. */
#define PIN_YELLOW_PRE 4U
#define PIN_GREEN 5U
#define PIN_YELLOW_POST 18U
#define PIN_RED 4U

typedef struct {
  uint32_t mask;
  uint32_t hold_ms;
} traffic_phase_t;

static uint32_t pins_all_mask(void) {
  return (UINT32_C(1) << 4U) | (UINT32_C(1) << 5U) | (UINT32_C(1) << 18U);
}

static void leds_init(uint32_t all_mask) {
  const gpio_config_t cfg = {
      .pin_bit_mask = all_mask,
      .mode = GPIO_MODE_OUTPUT,
      .pull_up_en = GPIO_PULLUP_DISABLE,
      .pull_down_en = GPIO_PULLDOWN_DISABLE,
      .intr_type = GPIO_INTR_DISABLE,
  };
  (void)gpio_config(&cfg);
  REG_WRITE(GPIO_OUT_W1TC_REG, all_mask);
}

static void traffic_apply_phase(uint32_t all_mask, uint32_t active_mask) {
  const uint32_t clear_mask = all_mask & ~active_mask;
  if (clear_mask != 0U) {
    REG_WRITE(GPIO_OUT_W1TC_REG, clear_mask);
  }
  if (active_mask != 0U) {
    REG_WRITE(GPIO_OUT_W1TS_REG, active_mask);
  }
}

void app_main(void) {
  const uint32_t all_mask = pins_all_mask();
  leds_init(all_mask);

  /* Порядок: жёлтый -> зелёный -> жёлтый -> красный */
  const traffic_phase_t phases[] = {
      {.mask = UINT32_C(1) << PIN_YELLOW_PRE, .hold_ms = 1200U},
      {.mask = UINT32_C(1) << PIN_GREEN, .hold_ms = 4500U},
      {.mask = UINT32_C(1) << PIN_YELLOW_POST, .hold_ms = 1500U},
      {.mask = UINT32_C(1) << PIN_RED, .hold_ms = 4000U},
  };
  const size_t phase_count = sizeof(phases) / sizeof(phases[0]);
  size_t idx = 0U;

  while (1) {
    const traffic_phase_t phase = phases[idx];
    traffic_apply_phase(all_mask, phase.mask);
    vTaskDelay(pdMS_TO_TICKS(phase.hold_ms));
    idx = (idx + 1U) % phase_count;
  }
}
