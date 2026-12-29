#include <stddef.h>
#include <stdint.h>

#include "driver/ledc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

typedef struct {
  uint32_t mask;
  uint32_t hold_ms;
  uint32_t fade_ms;
} chase_step_t;

static const uint8_t k_leds[] = {4U, 5U, 18U};
static const ledc_channel_t k_channels[] = {
    LEDC_CHANNEL_0,
    LEDC_CHANNEL_1,
    LEDC_CHANNEL_2,
};

#define LEDC_MODE       LEDC_LOW_SPEED_MODE
#define LEDC_TIMER      LEDC_TIMER_0
#define LEDC_DUTY_RES   LEDC_TIMER_13_BIT /* 0..8191 */
#define LEDC_MAX_DUTY   ((1U << LEDC_DUTY_RES) - 1U)
#define LEDC_FREQ_HZ    5000U

static void leds_pwm_init(void) {
  const ledc_timer_config_t timer_cfg = {
      .speed_mode = LEDC_MODE,
      .duty_resolution = LEDC_DUTY_RES,
      .timer_num = LEDC_TIMER,
      .freq_hz = LEDC_FREQ_HZ,
      .clk_cfg = LEDC_AUTO_CLK,
  };
  (void)ledc_timer_config(&timer_cfg);

  const size_t count = sizeof(k_leds) / sizeof(k_leds[0]);
  for (size_t i = 0; i < count; ++i) {
    const ledc_channel_config_t ch_cfg = {
        .gpio_num = k_leds[i],
        .speed_mode = LEDC_MODE,
        .channel = k_channels[i],
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = LEDC_TIMER,
        .duty = 0U,
        .hpoint = 0U,
    };
    (void)ledc_channel_config(&ch_cfg);
  }

  (void)ledc_fade_func_install(0);
}

static void leds_apply_mask_pwm(uint32_t active_mask, uint32_t fade_ms) {
  const size_t count = sizeof(k_leds) / sizeof(k_leds[0]);
  for (size_t i = 0; i < count; ++i) {
    const uint32_t pin_bit = UINT32_C(1) << k_leds[i];
    const uint32_t target_duty = (active_mask & pin_bit) != 0U ? LEDC_MAX_DUTY : 0U;

    if (fade_ms > 0U) {
      (void)ledc_set_fade_with_time(LEDC_MODE, k_channels[i], target_duty, fade_ms);
      (void)ledc_fade_start(LEDC_MODE, k_channels[i], LEDC_FADE_NO_WAIT);
    } else {
      (void)ledc_set_duty(LEDC_MODE, k_channels[i], target_duty);
      (void)ledc_update_duty(LEDC_MODE, k_channels[i]);
    }
  }
}


void app_main(void) {
  leds_pwm_init();

  const chase_step_t steps[] = {
      {.mask = UINT32_C(1) << 4U,  .hold_ms = 120U, .fade_ms = 80U},
      {.mask = UINT32_C(1) << 5U,  .hold_ms = 120U, .fade_ms = 80U},
      {.mask = UINT32_C(1) << 18U, .hold_ms = 450U, .fade_ms = 120U},
      {.mask = 0U,                 .hold_ms = 180U, .fade_ms = 120U},
  };
  const size_t step_count = sizeof(steps) / sizeof(steps[0]);
  size_t step_idx = 0U;

  while (1) {
    const chase_step_t step = steps[step_idx];
    leds_apply_mask_pwm(step.mask, step.fade_ms);
    vTaskDelay(pdMS_TO_TICKS(step.hold_ms));
    step_idx = (step_idx + 1U) % step_count;
  }
}
