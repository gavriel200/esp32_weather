#include "draw.h"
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

void init_wifi() {
  ESP_LOGI(TAG, "wifi init");
  esp_err_t status = 1;
  while (status != 0) {
    ESP_LOGI(TAG, "trying to connect wifi");
    status = wifi_init();
  }
}

void init_time() {
  ESP_LOGI(TAG, "time sync init");
  time_sync_init();

  esp_err_t status = 1;
  while (status != 0) {
    ESP_LOGI(TAG, "wait for sync");
    status = time_sync_wait_for_sync();
  }
}

void init_drivers() {
  // if there is an error its probably wont be fixable with retries
  ESP_LOGI(TAG, "init drivers:");

  ESP_LOGI(TAG, " gpio init");
  gpio_init();
  ESP_LOGI(TAG, " spi init");
  spi_init();
}

void app_main() {
  init_wifi();

  init_time();

  init_drivers();

  ESP_LOGI(TAG, "epaper display init");
  epd_init();

  ESP_LOGI(TAG, "cleaning screen");
  epd_clean_screen();
  epd_refresh_screen();

  ESP_LOGI(TAG, "draw welcome screen");
  draw_startup();

  ESP_LOGI(TAG, "draw screen");
  weather_cron();

  ESP_LOGI(TAG, "starting cron");
  xTaskCreate(daily_scheduler_task,  // function
              "daily_scheduler",     // task name (for debugging)
              4096,                  // stack size in bytes
              NULL,                  // parameters (none needed)
              5,                     // priority
              NULL                   // task handle (don't need it)
  );
}