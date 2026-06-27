#include "weather.h"

#include "buffers.h"
#include "epd.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "time_sync.h"
#include "wifi.h"

static const char* TAG = "weather";

static char* days_order[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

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

void draw_string_small(char* str, uint16_t x, uint16_t y) {
  uint8_t pnt = 0;
  while (str[pnt] != '\0') {
    switch (str[pnt]) {
      case '0':
        epd_write_block(x + pnt * width_0_small, y, width_0_small,
                        height_0_small, buf_0_small);
        break;
      case '1':
        epd_write_block(x + pnt * width_1_small, y, width_1_small,
                        height_1_small, buf_1_small);
        break;
      case '2':
        epd_write_block(x + pnt * width_2_small, y, width_2_small,
                        height_2_small, buf_2_small);
        break;
      case '3':
        epd_write_block(x + pnt * width_3_small, y, width_3_small,
                        height_3_small, buf_3_small);
        break;
      case '4':
        epd_write_block(x + pnt * width_4_small, y, width_4_small,
                        height_4_small, buf_4_small);
        break;
      case '5':
        epd_write_block(x + pnt * width_5_small, y, width_5_small,
                        height_5_small, buf_5_small);
        break;
      case '6':
        epd_write_block(x + pnt * width_6_small, y, width_6_small,
                        height_6_small, buf_6_small);
        break;
      case '7':
        epd_write_block(x + pnt * width_7_small, y, width_7_small,
                        height_7_small, buf_7_small);
        break;
      case '8':
        epd_write_block(x + pnt * width_8_small, y, width_8_small,
                        height_8_small, buf_8_small);
        break;
      case '9':
        epd_write_block(x + pnt * width_9_small, y, width_9_small,
                        height_9_small, buf_9_small);
        break;
      case '-':
        epd_write_block(x + pnt * width_dash_small, y, width_dash_small,
                        height_dash_small, buf_dash_small);
        break;

      default:
        ESP_LOGI(TAG, "invalid draw string small: %s", str);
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

void draw_day_small(char* str, uint16_t x, uint16_t y) {
  if (strcmp(str, "Sun") == 0) {
    epd_write_block(x, y, width_Sun_small, height_Sun_small, buf_Sun_small);
    return;
  } else if (strcmp(str, "Mon") == 0) {
    epd_write_block(x, y, width_Mon_small, height_Mon_small, buf_Mon_small);
    return;
  } else if (strcmp(str, "Tue") == 0) {
    epd_write_block(x, y, width_Tue_small, height_Tue_small, buf_Tue_small);
    return;
  } else if (strcmp(str, "Wed") == 0) {
    epd_write_block(x, y, width_Wed_small, height_Wed_small, buf_Wed_small);
    return;
  } else if (strcmp(str, "Thu") == 0) {
    epd_write_block(x, y, width_Thu_small, height_Thu_small, buf_Thu_small);
    return;
  } else if (strcmp(str, "Fri") == 0) {
    epd_write_block(x, y, width_Fri_small, height_Fri_small, buf_Fri_small);
    return;
  } else if (strcmp(str, "Sat") == 0) {
    epd_write_block(x, y, width_Sat_small, height_Sat_small, buf_Sat_small);
    return;
  }
  ESP_LOGI(TAG, "invalid draw day: %s", str);
}

void draw_weather_code(uint8_t code, uint16_t x, uint16_t y) {
  ESP_LOGI(TAG, "weather code is: %d, x: %d, y: %d", code, x, y);
  if (code == 0) {  // Clear sky
    epd_write_block(x, y, width_sunny, height_sunny, buf_sunny);

  } else if (code == 1) {  // Mainly clear
    epd_write_block(x, y, width_sunny, height_sunny, buf_sunny);

  } else if (code == 2) {  // Partly cloudy
    epd_write_block(x, y, width_sunny_cloud, height_sunny_cloud,
                    buf_sunny_cloud);

  } else if (code == 3) {  // Overcast
    epd_write_block(x, y, width_cloudy, height_cloudy, buf_cloudy);

  } else if (code == 45) {  // Fog
    epd_write_block(x, y, width_foggy2, height_foggy2, buf_foggy2);

  } else if (code == 48) {  // Depositing rime fog
    epd_write_block(x, y, width_foggy2, height_foggy2, buf_foggy2);

  } else if (code == 51) {  // Light drizzle
    epd_write_block(x, y, width_light_rain, height_light_rain, buf_light_rain);

  } else if (code == 53) {  // Moderate drizzle
    epd_write_block(x, y, width_light_rain, height_light_rain, buf_light_rain);

  } else if (code == 55) {  // Dense drizzle
    epd_write_block(x, y, width_light_rain, height_light_rain, buf_light_rain);

  } else if (code == 56) {  // Light freezing drizzle
    epd_write_block(x, y, width_light_rain, height_light_rain, buf_light_rain);

  } else if (code == 57) {  // Dense freezing drizzle
    epd_write_block(x, y, width_heavy_rain, height_heavy_rain, buf_heavy_rain);

  } else if (code == 61) {  // Slight rain
    epd_write_block(x, y, width_light_rain, height_light_rain, buf_light_rain);

  } else if (code == 63) {  // Moderate rain
    epd_write_block(x, y, width_heavy_rain, height_heavy_rain, buf_heavy_rain);

  } else if (code == 65) {  // Heavy rain
    epd_write_block(x, y, width_heavy_rain, height_heavy_rain, buf_heavy_rain);

  } else if (code == 66) {  // Light freezing rain
    epd_write_block(x, y, width_heavy_rain, height_heavy_rain, buf_heavy_rain);

  } else if (code == 67) {  // Heavy freezing rain
    epd_write_block(x, y, width_heavy_rain, height_heavy_rain, buf_heavy_rain);

  } else if (code == 71) {  // Slight snow
    epd_write_block(x, y, width_snow, height_snow, buf_snow);

  } else if (code == 73) {  // Moderate snow
    epd_write_block(x, y, width_snow, height_snow, buf_snow);

  } else if (code == 75) {  // Heavy snow
    epd_write_block(x, y, width_snow, height_snow, buf_snow);

  } else if (code == 77) {  // Snow grains
    epd_write_block(x, y, width_snow, height_snow, buf_snow);

  } else if (code == 80) {  // Slight rain showers
    epd_write_block(x, y, width_light_rain, height_light_rain, buf_light_rain);

  } else if (code == 81) {  // Moderate rain showers
    epd_write_block(x, y, width_heavy_rain, height_heavy_rain, buf_heavy_rain);

  } else if (code == 82) {  // Violent rain showers
    epd_write_block(x, y, width_heavy_rain, height_heavy_rain, buf_heavy_rain);

  } else if (code == 85) {  // Slight snow showers
    epd_write_block(x, y, width_snow, height_snow, buf_snow);

  } else if (code == 86) {  // Heavy snow showers
    epd_write_block(x, y, width_snow, height_snow, buf_snow);

  } else if (code == 95) {  // Thunderstorm
    epd_write_block(x, y, width_storm, height_storm, buf_storm);

  } else if (code == 96) {  // Thunderstorm with slight hail
    epd_write_block(x, y, width_storm, height_storm, buf_storm);

  } else if (code == 99) {  // Thunderstorm with heavy hail
    epd_write_block(x, y, width_storm, height_storm, buf_storm);
  }
}

void draw_weather_code_small(uint8_t code, uint16_t x, uint16_t y) {
  ESP_LOGI(TAG, "weather code is: %d, x: %d, y: %d", code, x, y);
  if (code == 0) {  // Clear sky
    epd_write_block(x, y, width_sunny_small, height_sunny_small,
                    buf_sunny_small);

  } else if (code == 1) {  // Mainly clear
    epd_write_block(x, y, width_sunny_small, height_sunny_small,
                    buf_sunny_small);

  } else if (code == 2) {  // Partly cloudy
    epd_write_block(x, y, width_sunny_cloud_small, height_sunny_cloud_small,
                    buf_sunny_cloud_small);

  } else if (code == 3) {  // Overcast
    epd_write_block(x, y, width_cloudy_small, height_cloudy_small,
                    buf_cloudy_small);

  } else if (code == 45) {  // Fog
    epd_write_block(x, y, width_foggy2_small, height_foggy2_small,
                    buf_foggy2_small);

  } else if (code == 48) {  // Depositing rime fog
    epd_write_block(x, y, width_foggy2_small, height_foggy2_small,
                    buf_foggy2_small);

  } else if (code == 51) {  // Light drizzle
    epd_write_block(x, y, width_light_rain_small, height_light_rain_small,
                    buf_light_rain_small);

  } else if (code == 53) {  // Moderate drizzle
    epd_write_block(x, y, width_light_rain_small, height_light_rain_small,
                    buf_light_rain_small);

  } else if (code == 55) {  // Dense drizzle
    epd_write_block(x, y, width_light_rain_small, height_light_rain_small,
                    buf_light_rain_small);

  } else if (code == 56) {  // Light freezing drizzle
    epd_write_block(x, y, width_light_rain_small, height_light_rain_small,
                    buf_light_rain_small);

  } else if (code == 57) {  // Dense freezing drizzle
    epd_write_block(x, y, width_heavy_rain_small, height_heavy_rain_small,
                    buf_heavy_rain_small);

  } else if (code == 61) {  // Slight rain
    epd_write_block(x, y, width_light_rain_small, height_light_rain_small,
                    buf_light_rain_small);

  } else if (code == 63) {  // Moderate rain
    epd_write_block(x, y, width_heavy_rain_small, height_heavy_rain_small,
                    buf_heavy_rain_small);

  } else if (code == 65) {  // Heavy rain
    epd_write_block(x, y, width_heavy_rain_small, height_heavy_rain_small,
                    buf_heavy_rain_small);

  } else if (code == 66) {  // Light freezing rain
    epd_write_block(x, y, width_heavy_rain_small, height_heavy_rain_small,
                    buf_heavy_rain_small);

  } else if (code == 67) {  // Heavy freezing rain
    epd_write_block(x, y, width_heavy_rain_small, height_heavy_rain_small,
                    buf_heavy_rain_small);

  } else if (code == 71) {  // Slight snow
    epd_write_block(x, y, width_snow_small, height_snow_small, buf_snow_small);

  } else if (code == 73) {  // Moderate snow
    epd_write_block(x, y, width_snow_small, height_snow_small, buf_snow_small);

  } else if (code == 75) {  // Heavy snow
    epd_write_block(x, y, width_snow_small, height_snow_small, buf_snow_small);

  } else if (code == 77) {  // Snow grains
    epd_write_block(x, y, width_snow_small, height_snow_small, buf_snow_small);

  } else if (code == 80) {  // Slight rain showers
    epd_write_block(x, y, width_light_rain_small, height_light_rain_small,
                    buf_light_rain_small);

  } else if (code == 81) {  // Moderate rain showers
    epd_write_block(x, y, width_heavy_rain_small, height_heavy_rain_small,
                    buf_heavy_rain_small);

  } else if (code == 82) {  // Violent rain showers
    epd_write_block(x, y, width_heavy_rain_small, height_heavy_rain_small,
                    buf_heavy_rain_small);

  } else if (code == 85) {  // Slight snow showers
    epd_write_block(x, y, width_snow_small, height_snow_small, buf_snow_small);

  } else if (code == 86) {  // Heavy snow showers
    epd_write_block(x, y, width_snow_small, height_snow_small, buf_snow_small);

  } else if (code == 95) {  // Thunderstorm
    epd_write_block(x, y, width_storm_small, height_storm_small,
                    buf_storm_small);

  } else if (code == 96) {  // Thunderstorm with slight hail
    epd_write_block(x, y, width_storm_small, height_storm_small,
                    buf_storm_small);

  } else if (code == 99) {  // Thunderstorm with heavy hail
    epd_write_block(x, y, width_storm_small, height_storm_small,
                    buf_storm_small);
  }
}

uint8_t find_current_day_index(char* current_day) {
  for (size_t i = 0; i < 7; i++) {
    if (strcmp(current_day, days_order[i]) == 0) {
      return i;
    }
  }

  printf("invalid day couldnt find in list: %s", current_day);
  return 0;
}

void draw_screen() {
  // get the current date
  wifi_http_get();
  current_date_s current_date = time_sync_get_date();
  current_temp_s current_temp = wifi_get_current_temp();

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

  epd_write_block(8, 8, width_whats_the_weather, height_whats_the_weather,
                  buf_whats_the_weather);
  epd_write_block(8, 35, width_pin_point, height_pin_point, buf_pin_point);
  epd_write_block(32, 35, width_ramat_gan, height_ramat_gan, buf_ramat_gan);
  epd_write_block(200, 125, width_day_temp, height_day_temp, buf_day_temp);
  epd_write_block(200, 177, width_day_time, height_day_time, buf_day_time);

  for (size_t i = 0; i < 24; i++) {
    epd_write_block(200 + 8 * i, 125 + 50 - current_temp.day_temp[i],
                    width_temp_line, height_temp_line, buf_temp_line);
  }

  draw_string(current_date.date, 200, 20);
  draw_day(current_date.day, 336, 20);

  draw_string(current_temp.temp, 216, 85);

  draw_weather_code(current_temp.weather_code[0], 8, 95);

  uint8_t current_day_index = find_current_day_index(current_date.day);

  for (size_t i = 0; i < 7; i++) {
    draw_weather_code_small(current_temp.weather_code[i], 8 + (8 * 7 * i), 205);
    draw_string_small(current_temp.week_temp[i], 8 + (8 * 7 * i), 260);
    draw_day_small(days_order[current_day_index], 8 + (56 * i), 280);

    current_day_index++;
    if (current_day_index >= 7) {
      current_day_index = 0;
    }
  }

  refresh_screen();

  // vTaskDelay(pdMS_TO_TICKS(2000));

  // draw_weather_code(0, 8, 100);

  // refresh_screen();

  // vTaskDelay(pdMS_TO_TICKS(2000));

  // draw_weather_code(2, 8, 100);

  // refresh_screen();

  // vTaskDelay(pdMS_TO_TICKS(2000));

  // draw_weather_code(3, 8, 100);

  // refresh_screen();

  // vTaskDelay(pdMS_TO_TICKS(2000));

  // draw_weather_code(45, 8, 100);

  // refresh_screen();

  // vTaskDelay(pdMS_TO_TICKS(2000));

  // draw_weather_code(51, 8, 100);

  // refresh_screen();

  // vTaskDelay(pdMS_TO_TICKS(2000));

  // draw_weather_code(57, 8, 100);

  // refresh_screen();

  // vTaskDelay(pdMS_TO_TICKS(2000));

  // draw_weather_code(71, 8, 100);

  // refresh_screen();

  // vTaskDelay(pdMS_TO_TICKS(2000));

  // draw_weather_code(95, 8, 100);

  // refresh_screen();
}