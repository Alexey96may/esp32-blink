#include <stddef.h>
#include <stdint.h>

#include "driver/ledc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define PIN_RED    18U
#define PIN_YELLOW 5U
#define PIN_GREEN  4U

#define PIN_MASK(pin) (UINT32_C(1) << (pin))

#define LEDC_MODE       LEDC_LOW_SPEED_MODE
#define LEDC_TIMER      LEDC_TIMER_0
#define LEDC_DUTY_RES   LEDC_TIMER_10_BIT
#define LEDC_DUTY_MAX   ((1U << 10) - 1U)
#define LEDC_FADE_MS    700U

typedef struct {
    uint32_t mask;
    uint32_t fade_mask;
    uint32_t fade_in_mask;
    uint32_t hold_ms;
    uint32_t fade_ms;
    uint32_t fade_in_ms;
} traffic_phase_t;

typedef struct {
    uint32_t pin;
    ledc_channel_t channel;
} led_slot_t;

static const led_slot_t g_leds[] = {
    {.pin = PIN_RED,    .channel = LEDC_CHANNEL_0},
    {.pin = PIN_YELLOW, .channel = LEDC_CHANNEL_1},
    {.pin = PIN_GREEN,  .channel = LEDC_CHANNEL_2},
};

static uint32_t pins_all_mask(void) {
    return PIN_MASK(PIN_RED) | PIN_MASK(PIN_YELLOW) | PIN_MASK(PIN_GREEN);
}

static void leds_init(void) {
    const ledc_timer_config_t timer_cfg = {
        .speed_mode = LEDC_MODE,
        .duty_resolution = LEDC_DUTY_RES,
        .timer_num = LEDC_TIMER,
        .freq_hz = 5000,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    (void)ledc_timer_config(&timer_cfg);

    for (size_t i = 0U; i < sizeof(g_leds) / sizeof(g_leds[0]); i++) {
        const ledc_channel_config_t ch_cfg = {
            .gpio_num = (int)g_leds[i].pin,
            .speed_mode = LEDC_MODE,
            .channel = g_leds[i].channel,
            .intr_type = LEDC_INTR_DISABLE,
            .timer_sel = LEDC_TIMER,
            .duty = 0U,
            .hpoint = 0,
        };
        (void)ledc_channel_config(&ch_cfg);
    }

    (void)ledc_fade_func_install(0);
}

static void traffic_apply_phase(uint32_t all_mask,
                                uint32_t prev_mask,
                                uint32_t active_mask,
                                uint32_t fade_in_mask,
                                uint32_t fade_in_ms) {
    for (size_t i = 0U; i < sizeof(g_leds) / sizeof(g_leds[0]); i++) {
        const uint32_t bit = PIN_MASK(g_leds[i].pin);
        if ((all_mask & bit) == 0U) {
            continue;
        }

        const bool is_active = (active_mask & bit) != 0U;
        const bool was_active = (prev_mask & bit) != 0U;
        const bool want_fade_in = is_active && !was_active &&
                                  ((fade_in_mask & bit) != 0U) && (fade_in_ms > 0U);

        if (want_fade_in) {
            (void)ledc_set_fade_with_time(LEDC_MODE, g_leds[i].channel,
                                          LEDC_DUTY_MAX, (int)fade_in_ms);
            (void)ledc_fade_start(LEDC_MODE, g_leds[i].channel, LEDC_FADE_NO_WAIT);
        } else {
            const uint32_t target_duty = is_active ? LEDC_DUTY_MAX : 0U;
            (void)ledc_set_duty(LEDC_MODE, g_leds[i].channel, target_duty);
            (void)ledc_update_duty(LEDC_MODE, g_leds[i].channel);
        }
    }
}

static void traffic_fade_out_mask(uint32_t fade_mask, uint32_t fade_ms) {
    if (fade_mask == 0U || fade_ms == 0U) {
        return;
    }

    for (size_t i = 0U; i < sizeof(g_leds) / sizeof(g_leds[0]); i++) {
        if ((fade_mask & PIN_MASK(g_leds[i].pin)) != 0U) {
            (void)ledc_set_fade_with_time(LEDC_MODE, g_leds[i].channel, 0U, (int)fade_ms);
            (void)ledc_fade_start(LEDC_MODE, g_leds[i].channel, LEDC_FADE_NO_WAIT);
        }
    }

    vTaskDelay(pdMS_TO_TICKS(fade_ms + 30U));
}

void app_main(void) {
    const uint32_t all_mask = pins_all_mask();
    leds_init();

    const traffic_phase_t phases[] = {
        {
            .mask = PIN_MASK(PIN_RED),
            .fade_mask = 0U,
            .fade_in_mask = PIN_MASK(PIN_RED),
            .hold_ms = 12000U,
            .fade_ms = 0U,
            .fade_in_ms = 400U,
        },
        {
            .mask = PIN_MASK(PIN_RED) | PIN_MASK(PIN_YELLOW),
            .fade_mask = PIN_MASK(PIN_RED) | PIN_MASK(PIN_YELLOW),
            .fade_in_mask = PIN_MASK(PIN_YELLOW),
            .hold_ms = 2500U,
            .fade_ms = LEDC_FADE_MS,
            .fade_in_ms = 350U,
        },
        {
            .mask = PIN_MASK(PIN_GREEN),
            .fade_mask = PIN_MASK(PIN_GREEN),
            .fade_in_mask = PIN_MASK(PIN_GREEN),
            .hold_ms = 15000U,
            .fade_ms = LEDC_FADE_MS,
            .fade_in_ms = 400U,
        },
        {
            .mask = PIN_MASK(PIN_YELLOW),
            .fade_mask = PIN_MASK(PIN_YELLOW),
            .fade_in_mask = PIN_MASK(PIN_YELLOW),
            .hold_ms = 3000U,
            .fade_ms = LEDC_FADE_MS,
            .fade_in_ms = 300U,
        },
    };
    const size_t phase_count = sizeof(phases) / sizeof(phases[0]);
    size_t idx = 0U;
    uint32_t prev_mask = 0U;

    while (1) {
        const traffic_phase_t phase = phases[idx];
        const uint32_t used_ms = phase.fade_in_ms + phase.fade_ms;
        const uint32_t hold_tail = (phase.hold_ms > used_ms)
                                       ? (phase.hold_ms - used_ms)
                                       : 0U;

        traffic_apply_phase(all_mask,
                            prev_mask,
                            phase.mask,
                            phase.fade_in_mask,
                            phase.fade_in_ms);

        if (phase.fade_in_ms > 0U && (phase.fade_in_mask & phase.mask & ~prev_mask) != 0U) {
            vTaskDelay(pdMS_TO_TICKS(phase.fade_in_ms + 20U));
        }

        if (hold_tail > 0U) {
            vTaskDelay(pdMS_TO_TICKS(hold_tail));
        }

        traffic_fade_out_mask(phase.fade_mask, phase.fade_ms);
        prev_mask = phase.mask & ~phase.fade_mask;
        idx = (idx + 1U) % phase_count;
    }
}