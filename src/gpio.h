#include <esp_err.h>

#define PIN_MOSI 23
#define PIN_CLK 18
#define PIN_CS 5
#define PIN_DC 15
#define PIN_RST 4
#define PIN_BUSY 34

esp_err_t gpio_init();

void hw_reset();

void wait_busy();

void gpio_command();

void gpio_data();