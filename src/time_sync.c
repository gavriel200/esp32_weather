#include "time_sync.h"

#include <time.h>

#include "esp_log.h"
#include "esp_sntp.h"

static const char* TAG = "time_sync";

// Called automatically when SNTP sync completes
void time_sync_notification_cb(struct timeval* tv) {
  ESP_LOGI(TAG, "Time synchronized!");
  // tv->tv_sec is the current Unix timestamp
}

void time_sync_init() {
  ESP_LOGI(TAG, "Initializing SNTP...");

  // 1. Set the sync mode
  //    SNTP_SYNC_MODE_IMMED  → set clock immediately on first response
  //    SNTP_SYNC_MODE_SMOOTH → gradually adjust (good for running systems)
  esp_sntp_setoperatingmode(SNTP_SYNC_MODE_IMMED);

  // 2. Point at an NTP server (you can add up to 3)
  esp_sntp_setservername(0, "pool.ntp.org");     // primary
  esp_sntp_setservername(1, "time.google.com");  // fallback

  // 3. Register callback (optional but useful)
  sntp_set_time_sync_notification_cb(time_sync_notification_cb);

  // 4. Start the SNTP service
  esp_sntp_init();
}

esp_err_t time_sync_wait_for_sync() {
  // Block until the clock is set (with a timeout)
  int retry = 0;
  const int max_retries = 15;

  while (sntp_get_sync_status() == SNTP_SYNC_STATUS_RESET &&
         ++retry < max_retries) {
    ESP_LOGI(TAG, "Waiting for SNTP sync... (%d/%d)", retry, max_retries);
    vTaskDelay(pdMS_TO_TICKS(2000));  // wait 2s between checks
  }

  if (retry == max_retries) {
    ESP_LOGE(TAG, "Failed to sync time!");
    return ESP_FAIL;
  }

  // Set the timezone to Israel (IST/IDT with DST rules):
  //   DST starts the Friday on/after March 23 at 02:00,
  //   DST ends the last Sunday of October at 02:00.
  // Format: POSIX TZ string
  setenv("TZ", "IST-2IDT,M3.4.4/26,M10.5.0", 1);
  tzset();  // apply the TZ variable

  return ESP_OK;
}

current_date_s time_sync_get_date() {
  time_t now;
  struct tm timeinfo;

  time(&now);                    // get current Unix timestamp
  localtime_r(&now, &timeinfo);  // convert to local time struct

  current_date_s current_date = {0};

  char buffer_test[100];
  strftime(buffer_test, sizeof(buffer_test), "%H:%M:%S", &timeinfo);
  ESP_LOGI(TAG, "time: %s", buffer_test);

  strftime(current_date.date, sizeof(current_date.date), "%d/%m/%y", &timeinfo);
  strftime(current_date.day, sizeof(current_date.day), "%a", &timeinfo);
  ESP_LOGI(TAG, "date: %s", current_date.date);
  ESP_LOGI(TAG, "date: %s", current_date.day);

  return current_date;
}