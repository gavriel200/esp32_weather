#include "weather.h"

#include "buffers.h"
#include "epd.h"
#include "esp_log.h"
#include "time_sync.h"
#include "wifi.h"

static const char* TAG = "weather";

void draw_string(char* str, uint16_t x, uint16_t y) {
  uint8_t pnt = 0;
  while (str[pnt] != '\0') {
    switch (str[pnt]) {
      case '0':
        epd_write_block(x + pnt * width_0, y, width_0, height_0, buf_0);
        break;
      case '1':
        epd_write_block(x + pnt * width_1, y, width_1, height_1, buf_1);
        break;
      case '2':
        epd_write_block(x + pnt * width_2, y, width_2, height_2, buf_2);
        break;
      case '3':
        epd_write_block(x + pnt * width_3, y, width_3, height_3, buf_3);
        break;
      case '4':
        epd_write_block(x + pnt * width_4, y, width_4, height_4, buf_4);
        break;
      case '5':
        epd_write_block(x + pnt * width_5, y, width_5, height_5, buf_5);
        break;
      case '6':
        epd_write_block(x + pnt * width_6, y, width_6, height_6, buf_6);
        break;
      case '7':
        epd_write_block(x + pnt * width_7, y, width_7, height_7, buf_7);
        break;
      case '8':
        epd_write_block(x + pnt * width_8, y, width_8, height_8, buf_8);
        break;
      case '9':
        epd_write_block(x + pnt * width_9, y, width_9, height_9, buf_9);
        break;
      case '-':
        epd_write_block(x + pnt * width_dash, y, width_dash, height_dash,
                        buf_dash);
        break;
      case 'c':
        epd_write_block(x + pnt * width_celsius, y, width_celsius,
                        height_celsius, buf_celsius);
        break;
      case '.':
        epd_write_block(x + pnt * width_dot, y, width_dot, height_dot, buf_dot);
        break;
      case '/':
        epd_write_block(x + pnt * width_slash, y, width_slash, height_slash,
                        buf_slash);
        break;

      default:
        ESP_LOGI(TAG, "invalid draw string: %s", str);
        break;
    }

    pnt++;
    if (pnt > 50) {
      ESP_LOGI(TAG, "where is the null terminator");
      break;
    }
  }
}

void draw_day(char* str, uint16_t x, uint16_t y) {
  if (strcmp(str, "Sun") == 0) {
    epd_write_block(x, y, width_Sun, height_Sun, buf_Sun);
    return;
  } else if (strcmp(str, "Mon") == 0) {
    epd_write_block(x, y, width_Mon, height_Mon, buf_Mon);
    return;
  } else if (strcmp(str, "Tue") == 0) {
    epd_write_block(x, y, width_Tue, height_Tue, buf_Tue);
    return;
  } else if (strcmp(str, "Wed") == 0) {
    epd_write_block(x, y, width_Wed, height_Wed, buf_Wed);
    return;
  } else if (strcmp(str, "Thu") == 0) {
    epd_write_block(x, y, width_Thu, height_Thu, buf_Thu);
    return;
  } else if (strcmp(str, "Fri") == 0) {
    epd_write_block(x, y, width_Fri, height_Fri, buf_Fri);
    return;
  } else if (strcmp(str, "Sat") == 0) {
    epd_write_block(x, y, width_Sat, height_Sat, buf_Sat);
    return;
  }
  ESP_LOGI(TAG, "invalid draw day: %s", str);
}

void draw_screen() {
  // get the current date
  current_date_s current_date = time_sync_get_date();

  draw_string(current_date.date, 8, 50);
  draw_day(current_date.day, 208, 50);

  wifi_http_get();

  current_temp_s current_temp = wifi_get_current_temp();

  draw_string(current_temp.temp, 8, 75);

  refresh_screen();
}