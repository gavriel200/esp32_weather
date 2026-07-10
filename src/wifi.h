#include <esp_err.h>
#include <stdint.h>

typedef struct current_temp_s {
  esp_err_t status;
  // xx.x-xx.xc + null terminator
  char temp[11];
  uint8_t weather_code[7];
  uint8_t day_temp[24];
  // xx-xx + null terminator
  char week_temp[7][6];
} current_temp_s;

esp_err_t wifi_init();

esp_err_t wifi_check_connection();

esp_err_t wifi_http_get();

current_temp_s wifi_get_current_temp();
