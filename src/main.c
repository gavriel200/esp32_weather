#include "buffers.h"
#include "epd.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "gpio.h"
#include "http.h"
#include "nvs_flash.h"
#include "spi.h"
#include "time_sync.h"

static const char* TAG = "epaper";

const char* test = "2026-06-26";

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

      default:
        break;
    }

    pnt++;
    if (pnt > 50) {
      printf("where is the null terminator");
      break;
    }
  }
}

void app_main(void) {
  wifi_init();

  do_http_get();

  get_current_temp();

  initialize_sntp();
  wait_for_time_sync();
  print_current_time();

  ESP_LOGI(TAG, "Initialising drivers");

  gpio_init();
  spi_init();
  epd_init();

  ESP_LOGI(TAG, "cleaning screen");
  epd_clean_screen();

  ESP_LOGI(TAG, "waiting 5 secs");
  vTaskDelay(pdMS_TO_TICKS(5000));

  ESP_LOGI(TAG, "small block");

  epd_write_block(8, 8, width_0, height_0, buf_0);
  epd_write_block(8 + width_0, 8, width_1, height_1, buf_1);
  epd_write_block(8 + width_0 * 2, 8, width_2, height_2, buf_2);
  epd_write_block(8 + width_0 * 3, 8, width_3, height_3, buf_3);
  epd_write_block(8 + width_0 * 4, 8, width_4, height_4, buf_4);
  epd_write_block(8 + width_0 * 5, 8, width_5, height_5, buf_5);
  epd_write_block(8 + width_0 * 6, 8, width_6, height_6, buf_6);
  epd_write_block(8 + width_0 * 7, 8, width_7, height_7, buf_7);
  epd_write_block(8 + width_0 * 8, 8, width_8, height_8, buf_8);
  epd_write_block(8 + width_0 * 9, 8, width_9, height_9, buf_9);

  draw_string(test, 8, 50);

  refresh_screen();

  ESP_LOGI(TAG, "done");
}