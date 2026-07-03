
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
  esp_err_t status = 1;

  while (status != 0) {
    ESP_LOGI(TAG, "wifi init");
    status = wifi_init();
  }

  ESP_LOGI(TAG, "time sync init");
  time_sync_init();

  status = 1;
  while (status != 0) {
    ESP_LOGI(TAG, "wait for sync");
    status = time_sync_wait_for_sync();
  }

  ESP_LOGI(TAG, "init drivers:");

  ESP_LOGI(TAG, " gpio init");
  status = gpio_init();
  ESP_LOGI(TAG, " spi init");
  status = spi_init();

  ESP_LOGI(TAG, "epaper display init");
  epd_init();

  ESP_LOGI(TAG, "cleaning screen");
  epd_clean_screen();
  epd_refresh_screen();

  ESP_LOGI(TAG, "draw screen");
  draw_screen();

  ESP_LOGI(TAG, "done");
}