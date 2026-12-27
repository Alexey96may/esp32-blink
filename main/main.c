#include <stdint.h>
#include <stddef.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "soc/gpio_reg.h"

#define LED1_GPIO 4
#define LED2_GPIO 5
#define LED3_GPIO 18

void app_main(void)
{
    const uint8_t pins[] = { LED1_GPIO, LED2_GPIO, LED3_GPIO };
    const size_t count = sizeof(pins) / sizeof(pins[0]);

    uint32_t masks[3] = { 0 };
    uint64_t pin_bit_mask = 0;
    uint32_t all_masks = 0;

    for (size_t i = 0; i < count; i++) {
        masks[i] = (1u << pins[i]);
        pin_bit_mask |= (1ULL << pins[i]);
        all_masks |= masks[i];
    }

    gpio_config_t io_conf = {
        .pin_bit_mask = pin_bit_mask,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&io_conf));

    REG_WRITE(GPIO_OUT_W1TC_REG, all_masks);

    size_t current = 0;
    while (1) {
        size_t prev = (current + count - 1) % count;

        REG_WRITE(GPIO_OUT_W1TC_REG, masks[prev]);
        REG_WRITE(GPIO_OUT_W1TS_REG, masks[current]);

        current = (current + 1) % count;
        vTaskDelay(pdMS_TO_TICKS(300));
    }
}