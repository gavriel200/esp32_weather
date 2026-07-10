#include <esp_err.h>

typedef struct current_date_s {
  // xx-xx-xxxx + null terminator
  char date[11];
  // xxx + null terminator
  char day[4];
} current_date_s;

void time_sync_init();

esp_err_t time_sync_wait_for_sync();

current_date_s time_sync_get_date();
