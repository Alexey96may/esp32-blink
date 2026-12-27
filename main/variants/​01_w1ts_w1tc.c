#include <stdint.h>

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soc/gpio_reg.h"

#define LED_PIN_A 4U
#define LED_PIN_B 5U
#define LED_PIN_C 18U

#define LED_MASK                                                               \
  ((UINT32_C(1) << LED_PIN_A) | (UINT32_C(1) << LED_PIN_B) |                   \
   (UINT32_C(1) << LED_PIN_C))

static void leds_init(void) {
  const gpio_config_t cfg = {
      .pin_bit_mask = LED_MASK,
      .mode = GPIO_MODE_OUTPUT,
      .pull_up_en = GPIO_PULLUP_DISABLE,
      .pull_down_en = GPIO_PULLDOWN_DISABLE,
      .intr_type = GPIO_INTR_DISABLE,
  };
  (void)gpio_config(&cfg);
  REG_WRITE(GPIO_OUT_W1TC_REG, LED_MASK);
}

void app_main(void) {
  leds_init();

  while (1) {
    REG_WRITE(GPIO_OUT_W1TS_REG, LED_MASK);
    vTaskDelay(pdMS_TO_TICKS(500U));

    REG_WRITE(GPIO_OUT_W1TC_REG, LED_MASK);
    vTaskDelay(pdMS_TO_TICKS(500U));
  }
}
