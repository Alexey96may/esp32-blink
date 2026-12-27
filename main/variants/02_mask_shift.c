#include <stddef.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soc/gpio_reg.h"

static const uint8_t k_leds[] = {4U, 5U, 18U};

static uint32_t leds_all_mask(void) {
  uint32_t mask = 0U;
  for (size_t i = 0; i < sizeof(k_leds) / sizeof(k_leds[0]); ++i) {
    mask |= UINT32_C(1) << k_leds[i];
  }
  return mask;
}

static void leds_init(uint32_t mask) {
  const gpio_config_t cfg = {
      .pin_bit_mask = mask,
      .mode = GPIO_MODE_OUTPUT,
      .pull_up_en = GPIO_PULLUP_DISABLE,
      .pull_down_en = GPIO_PULLDOWN_DISABLE,
      .intr_type = GPIO_INTR_DISABLE,
  };
  (void)gpio_config(&cfg);
  REG_WRITE(GPIO_OUT_W1TC_REG, mask);
}

void app_main(void) {
  const uint32_t all_mask = leds_all_mask();
  leds_init(all_mask);

  size_t idx = 0U;
  const size_t count = sizeof(k_leds) / sizeof(k_leds[0]);

  while (1) {
    const uint32_t prev_mask = UINT32_C(1)
                               << k_leds[(idx + count - 1U) % count];
    const uint32_t curr_mask = UINT32_C(1) << k_leds[idx];

    REG_WRITE(GPIO_OUT_W1TC_REG, prev_mask);
    REG_WRITE(GPIO_OUT_W1TS_REG, curr_mask);

    idx = (idx + 1U) % count;
    vTaskDelay(pdMS_TO_TICKS(250U));
  }
}
