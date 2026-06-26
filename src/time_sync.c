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

void initialize_sntp() {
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

void wait_for_time_sync(void) {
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
    return;
  }

  // Now set the timezone (important!)
  // Format: POSIX TZ string
  setenv("TZ", "UTC+3", 1);  // UTC
  tzset();                   // apply the TZ variable
}

void print_current_time() {
  time_t now;
  struct tm timeinfo;

  time(&now);                    // get current Unix timestamp
  localtime_r(&now, &timeinfo);  // convert to local time struct

  char time_str[64];
  strftime(time_str, sizeof(time_str), "%d-%m-%Y %a", &timeinfo);
  ESP_LOGI(TAG, "Current date: %s", time_str);
}