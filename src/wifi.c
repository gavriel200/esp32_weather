#include "wifi.h"

#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "cJSON.h"
#include "esp_crt_bundle.h"
#include "esp_event.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

static const char* TAG = "wifi";

// Buffer to accumulate response
static char response_buffer[8192];
static int response_len = 0;

static EventGroupHandle_t wifi_event_group;
static volatile bool wifi_connected = false;
#define WIFI_CONNECTED_BIT BIT0

static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                               int32_t event_id, void* event_data) {
  if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
    wifi_connected = false;
    xEventGroupClearBits(wifi_event_group, WIFI_CONNECTED_BIT);
    ESP_LOGW(TAG, "WiFi disconnected, reconnecting...");
    esp_wifi_connect();  // just re-issue connect, it'll retry
  } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
    wifi_connected = true;
    xEventGroupSetBits(wifi_event_group, WIFI_CONNECTED_BIT);
    ESP_LOGI(TAG, "Got IP, connected");
  }
}

esp_err_t wifi_init() {
  esp_err_t status;
  status = nvs_flash_init();
  if (status != 0) {
    ESP_LOGI(TAG, "nvs_flash_init error with status: %d", status);
    return status;
  }

  status = esp_netif_init();
  if (status != 0) {
    ESP_LOGI(TAG, "esp_netif_init error with status: %d", status);
    return status;
  }

  status = esp_event_loop_create_default();
  if (status != 0) {
    ESP_LOGI(TAG, "esp_event_loop_create_default error with status: %d",
             status);
    return status;
  }

  esp_netif_create_default_wifi_sta();
  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  status = esp_wifi_init(&cfg);
  if (status != 0) {
    ESP_LOGI(TAG, "esp_wifi_init error with status: %d", status);
    return status;
  }

  status = esp_wifi_set_mode(WIFI_MODE_STA);
  if (status != 0) {
    ESP_LOGI(TAG, "esp_wifi_set_mode error with status: %d", status);
    return status;
  }

  wifi_config_t wifi_config = {.sta = {.ssid = "GTA", .password = "IKEA4TW1"}};
  status = esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
  if (status != 0) {
    ESP_LOGI(TAG, "esp_wifi_set_config error with status: %d", status);
    return status;
  }

  wifi_event_group = xEventGroupCreate();
  status = esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                               &wifi_event_handler, NULL, NULL);
  if (status != 0) {
    ESP_LOGI(TAG,
             "esp_event_handler_instance_register (WIFI_EVENT) error with "
             "status: %d",
             status);
    return status;
  }
  status = esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                               &wifi_event_handler, NULL, NULL);
  if (status != 0) {
    ESP_LOGI(
        TAG,
        "esp_event_handler_instance_register (IP_EVENT) error with status: %d",
        status);
    return status;
  }

  status = esp_wifi_start();
  if (status != 0) {
    ESP_LOGI(TAG, "esp_wifi_start error with status: %d", status);
    return status;
  }

  status = esp_wifi_connect();
  if (status != 0) {
    ESP_LOGI(TAG, "esp_wifi_connect error with status: %d", status);
    return status;
  }

  EventBits_t bits = xEventGroupWaitBits(wifi_event_group, WIFI_CONNECTED_BIT,
                                         pdFALSE, pdTRUE, pdMS_TO_TICKS(10000));
  if (!(bits & WIFI_CONNECTED_BIT)) {
    ESP_LOGE(TAG, "WiFi connect timed out");
    return ESP_FAIL;
  }

  return ESP_OK;
}

esp_err_t http_event_handler(esp_http_client_event_t* evt) {
  switch (evt->event_id) {
    case HTTP_EVENT_ON_DATA:
      // Append incoming chunk to buffer
      if (response_len + evt->data_len < sizeof(response_buffer)) {
        memcpy(response_buffer + response_len, evt->data, evt->data_len);
        response_len += evt->data_len;
        response_buffer[response_len] = '\0';  // null-terminate
      }
      break;

    case HTTP_EVENT_ON_FINISH:
      // Full response received — handle it here or set a flag
      break;

    case HTTP_EVENT_DISCONNECTED:
      response_len = 0;  // reset on disconnect
      break;

    default:
      break;
  }
  return ESP_OK;
}

esp_err_t wifi_check_connection() {
  if (!wifi_connected) {
    ESP_LOGW(TAG, "WiFi down, waiting for reconnect...");
    EventBits_t bits =
        xEventGroupWaitBits(wifi_event_group, WIFI_CONNECTED_BIT, pdFALSE,
                            pdTRUE, pdMS_TO_TICKS(15000));
    if (!(bits & WIFI_CONNECTED_BIT)) {
      ESP_LOGE(TAG, "Still no WiFi, skipping this cycle");
      return ESP_FAIL;
    }
    return ESP_OK;
  }
  return ESP_OK;
}

esp_err_t wifi_http_get(void) {
  const int max_retries = 3;
  int backoff_ms = 1000;

  for (int attempt = 1; attempt <= max_retries; attempt++) {
    response_len = 0;
    memset(response_buffer, 0, sizeof(response_buffer));

    esp_http_client_config_t config = {
        .url =
            "https://api.open-meteo.com/v1/"
            "forecast?latitude=31.5&longitude=34.75"
            "&daily=weather_code,temperature_2m_max,temperature_2m_min&hourly="
            "temperature_2m&timezone=Asia%2FJerusalem",
        .event_handler = http_event_handler,
        .method = HTTP_METHOD_GET,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .timeout_ms = 8000,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);
    esp_err_t err = esp_http_client_perform(client);
    int status = err == ESP_OK ? esp_http_client_get_status_code(client) : -1;
    esp_http_client_cleanup(client);

    if (err == ESP_OK && status == 200) {
      return ESP_OK;
    }

    ESP_LOGW(TAG, "Attempt %d/%d failed (err=%s, status=%d), retrying in %dms",
             attempt, max_retries, esp_err_to_name(err), status, backoff_ms);

    if (attempt < max_retries) {
      vTaskDelay(pdMS_TO_TICKS(backoff_ms));
      backoff_ms *= 2;  // exponential backoff
    }
  }

  ESP_LOGE(TAG, "All retry attempts failed");
  return ESP_FAIL;
}
current_temp_s wifi_get_current_temp() {
  current_temp_s current_temp = {0};

  cJSON* root = cJSON_Parse(response_buffer);
  if (root == NULL) {
    ESP_LOGI(TAG, "JSON parse error!\n");
    current_temp.status = ESP_FAIL;
    return current_temp;
  }

  cJSON* daily = cJSON_GetObjectItem(root, "daily");
  if (daily == NULL) {
    ESP_LOGI(TAG, "No 'daily' key found\n");
    cJSON_Delete(root);
    current_temp.status = ESP_FAIL;
    return current_temp;
  }

  cJSON* hourly = cJSON_GetObjectItem(root, "hourly");
  if (daily == NULL) {
    ESP_LOGI(TAG, "No 'hourly' key found\n");
    cJSON_Delete(root);
    current_temp.status = ESP_FAIL;
    return current_temp;
  }

  cJSON* max_arr = cJSON_GetObjectItem(daily, "temperature_2m_max");
  cJSON* temp_high = cJSON_GetArrayItem(max_arr, 0);
  if (cJSON_IsNumber(temp_high)) {
    ESP_LOGI(TAG, "Temp high: %.1f", temp_high->valuedouble);
  }

  cJSON* min_arr = cJSON_GetObjectItem(daily, "temperature_2m_min");
  cJSON* temp_low = cJSON_GetArrayItem(min_arr, 0);
  if (cJSON_IsNumber(temp_low)) {
    ESP_LOGI(TAG, "Temp low: %.1f", temp_low->valuedouble);
  }

  for (size_t i = 0; i < 7; i++) {
    cJSON* weekday_high_temp = cJSON_GetArrayItem(max_arr, i);
    cJSON* weekday_low_temp = cJSON_GetArrayItem(min_arr, i);
    snprintf(current_temp.week_temp[i], sizeof(current_temp.week_temp[i]),
             "%d-%d", (uint8_t)lroundf(weekday_high_temp->valuedouble),
             (uint8_t)lroundf(weekday_low_temp->valuedouble));
  }

  cJSON* code_arr = cJSON_GetObjectItem(daily, "weather_code");
  for (size_t i = 0; i < 7; i++) {
    cJSON* weather_code = cJSON_GetArrayItem(code_arr, i);
    current_temp.weather_code[i] = weather_code->valueint;
  }

  snprintf(current_temp.temp, sizeof(current_temp.temp), "%.1f-%.1fc",
           temp_high->valuedouble, temp_low->valuedouble);

  cJSON* temp_arr = cJSON_GetObjectItem(hourly, "temperature_2m");
  for (size_t i = 0; i < 24; i++) {
    cJSON* temp = cJSON_GetArrayItem(temp_arr, i);
    if (cJSON_IsNumber(temp)) {
      ESP_LOGI(TAG, "time-%d temp: %.1f", i, temp->valuedouble);
    }
    current_temp.day_temp[i] = (uint8_t)lroundf(temp->valuedouble);
  }

  cJSON_Delete(root);
  current_temp.status = ESP_OK;

  return current_temp;
}
