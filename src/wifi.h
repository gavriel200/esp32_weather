typedef struct current_temp_s {
  // xxxx-xxxxc + null terminator
  char temp[11];
} current_temp_s;

void wifi_init();

void wifi_http_get();

current_temp_s wifi_get_current_temp();
