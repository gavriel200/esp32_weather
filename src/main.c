
#include "epd.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "gpio.h"
#include "nvs_flash.h"
#include "spi.h"
#include "time_sync.h"
#include "weather.h"
#include "wifi.h"

static const char* TAG = "main";

const char* test = "2026-06-26";

void app_main() {
  ESP_LOGI(TAG, "wifi init");
  wifi_init();

  ESP_LOGI(TAG, "time sync init");
  time_sync_init();

  ESP_LOGI(TAG, "wait for sync");
  time_sync_wait_for_sync();

  ESP_LOGI(TAG, "init drivers:");

  ESP_LOGI(TAG, " gpio init");
  gpio_init();
  ESP_LOGI(TAG, " spi init");
  spi_init();

  ESP_LOGI(TAG, "epaper display init");
  epd_init();

  ESP_LOGI(TAG, "cleaning screen");
  epd_clean_screen();

  ESP_LOGI(TAG, "draw screen");
  draw_screen();

  // do_http_get();

  // get_current_temp();

  ESP_LOGI(TAG, "done");
}