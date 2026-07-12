#include "weather.h"

#include <time.h>

#include "buffers.h"
#include "draw.h"
#include "epd.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "time_sync.h"
#include "wifi.h"

// Longest single vTaskDelay chunk, in seconds. We sleep in chunks rather
// than one long delay so we never hand FreeRTOS a tick count close to
// overflowing, and so a spurious early wakeup just loops back and
// re-measures instead of misfiring.
#define SCHEDULER_MAX_CHUNK_SEC 3600

static const char* TAG = "weather";

static current_date_s current_date;
static current_temp_s current_temp;

void weather_wifi_fail() {
  ESP_LOGI(TAG, "failed to connect to wifi with status skipping this cron run");
  draw_no_wifi();
}

void weather_draw_boarders() {
  epd_write_block(192, 8, width_vertical_line, height_vertical_line,
                  buf_vertical_line);

  epd_write_block(8, 70, width_horizontal_line, height_horizontal_line,
                  buf_horizontal_line);
  epd_write_block(216, 70, width_horizontal_line, height_horizontal_line,
                  buf_horizontal_line);

  epd_write_block(8, 200, width_horizontal_line, height_horizontal_line,
                  buf_horizontal_line);
  epd_write_block(8 + width_horizontal_line, 200, width_horizontal_line,
                  height_horizontal_line, buf_horizontal_line);
  epd_write_block(400 - 8 - width_horizontal_line, 200, width_horizontal_line,
                  height_horizontal_line, buf_horizontal_line);

  epd_write_block(8, 250, width_horizontal_line, height_horizontal_line,
                  buf_horizontal_line);
  epd_write_block(8 + width_horizontal_line, 250, width_horizontal_line,
                  height_horizontal_line, buf_horizontal_line);
  epd_write_block(400 - 8 - width_horizontal_line, 250, width_horizontal_line,
                  height_horizontal_line, buf_horizontal_line);
}

void weather_draw_static_parts() {
  epd_write_block(8, 8, width_whats_the_weather, height_whats_the_weather,
                  buf_whats_the_weather);
  epd_write_block(8, 35, width_pin_point, height_pin_point, buf_pin_point);
  epd_write_block(32, 35, width_ramat_gan, height_ramat_gan, buf_ramat_gan);
  epd_write_block(200, 125, width_day_temp, height_day_temp, buf_day_temp);
  epd_write_block(200, 177, width_day_time, height_day_time, buf_day_time);

  // dash lines over the week
  uint8_t arr[] = {126, 136, 146, 156, 166};
  for (size_t i = 0; i < sizeof(arr); i++) {
    for (size_t j = 0; j < 24; j++) {
      epd_write_block(208 + 8 * j, arr[i], width_dash_line, height_dash_line,
                      buf_dash_line);
    }
  }
}

void weather_draw_week() {
  uint8_t current_day_index = draw_find_current_day_index(current_date.day);

  for (size_t i = 0; i < 7; i++) {
    draw_weather_code_small(current_temp.weather_code[i], 8 + (8 * 7 * i), 205);
    draw_string_small(current_temp.week_temp[i], 8 + (8 * 7 * i), 260);
    draw_day_small(days_order[current_day_index], 8 + (56 * i), 280);

    current_day_index++;
    if (current_day_index >= 7) {
      current_day_index = 0;
    }
  }
}

void weather_cron() {
  ESP_LOGI(TAG, "clean_screen");
  epd_clean_screen();

  ESP_LOGI(TAG, "checking if wifi is connected");
  esp_err_t status;
  status = wifi_check_connection();
  if (status != ESP_OK) {
    weather_wifi_fail();
    return;
  }

  // get the current date
  status = wifi_http_get();
  if (status != ESP_OK) {
    weather_wifi_fail();
    return;
  }

  current_date = time_sync_get_date();
  current_temp = wifi_get_current_temp();

  if (current_temp.status != ESP_OK) {
    weather_wifi_fail();
    return;
  }

  // |_____|____
  weather_draw_boarders();

  // whats the weather Ramat gan
  weather_draw_static_parts();

  // 10/07/26 Fri
  draw_string(current_date.date, 200, 20);
  draw_day(current_date.day, 336, 20);

  // cloudy
  draw_weather_code(current_temp.weather_code[0], 8, 95);

  // 31.3-19.8c*
  draw_string(current_temp.temp, 216, 85);

  // -___----_
  for (size_t i = 0; i < 24; i++) {
    epd_write_block(200 + 8 * i, 125 + 50 - current_temp.day_temp[i],
                    width_temp_line, height_temp_line, buf_temp_line);
  }

  // fri sat sun ...
  weather_draw_week();

  epd_refresh_screen();
}

static time_t weather_next_run_time(time_t now) {
  struct tm target;
  localtime_r(&now, &target);

  target.tm_hour = 0;
  target.tm_min = 1;
  target.tm_sec = 0;
  target.tm_isdst = -1;  // let mktime figure out DST for the target day

  time_t target_time = mktime(&target);

  if (target_time <= now) {
    // Already past 00:01 today - schedule for tomorrow. mktime() normalizes
    // an out-of-range tm_mday (e.g. day 32), so this handles month/DST
    // boundaries correctly.
    target.tm_mday += 1;
    target.tm_isdst = -1;
    target_time = mktime(&target);
  }

  return target_time;
}

void daily_scheduler_task(void* pvParameters) {
  (void)pvParameters;

  while (1) {
    time_t now = time(NULL);
    time_t next_run = weather_next_run_time(now);
    double seconds_left = difftime(next_run, now);

    ESP_LOGI(TAG, "next weather cron run in %.0f seconds", seconds_left);

    // Sleep in bounded chunks. This also means that if the device's clock
    // gets re-synced mid-wait, we're never stuck sleeping past a wildly
    // wrong original deadline for more than one chunk.
    while (seconds_left > 0) {
      double chunk = seconds_left > SCHEDULER_MAX_CHUNK_SEC
                         ? SCHEDULER_MAX_CHUNK_SEC
                         : seconds_left;
      vTaskDelay(pdMS_TO_TICKS((uint32_t)(chunk * 1000)));
      seconds_left -= chunk;
    }

    ESP_LOGI(TAG, "running daily weather cron");
    weather_cron();
  }
}