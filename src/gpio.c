#include "gpio.h"

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void gpio_init() {
  gpio_config_t out_conf = {
      .pin_bit_mask = (1ULL << PIN_DC) | (1ULL << PIN_RST),
      .mode = GPIO_MODE_OUTPUT,
      .pull_up_en = GPIO_PULLUP_DISABLE,
      .pull_down_en = GPIO_PULLDOWN_DISABLE,
      .intr_type = GPIO_INTR_DISABLE,
  };
  gpio_config(&out_conf);

  /* ── Input pin: BUSY ── */
  gpio_config_t in_conf = {
      .pin_bit_mask = (1ULL << PIN_BUSY),
      .mode = GPIO_MODE_INPUT,
      .pull_up_en = GPIO_PULLUP_DISABLE, /* display drives this line */
      .pull_down_en = GPIO_PULLDOWN_DISABLE,
      .intr_type = GPIO_INTR_DISABLE,
  };
  gpio_config(&in_conf);

  /* Start with RST and DC in known states */
  gpio_set_level(PIN_RST, 1);
  gpio_set_level(PIN_DC, 0);

  vTaskDelay(pdMS_TO_TICKS(100));
}

#include "spi.h"

void wait_busy() {
  while (gpio_get_level(PIN_BUSY) == 1) {
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void hw_reset() {
  gpio_set_level(PIN_RST, 1);
  vTaskDelay(pdMS_TO_TICKS(20));

  gpio_set_level(PIN_RST, 0);
  vTaskDelay(pdMS_TO_TICKS(2));

  gpio_set_level(PIN_RST, 1);
  vTaskDelay(pdMS_TO_TICKS(20));

  wait_busy();
}

void gpio_command() { gpio_set_level(PIN_DC, 0); }

void gpio_data() { gpio_set_level(PIN_DC, 1); }