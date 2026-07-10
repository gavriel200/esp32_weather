#include <stdint.h>

static char* days_order[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

void draw_string(char* str, uint16_t x, uint16_t y);

void draw_string_small(char* str, uint16_t x, uint16_t y);

void draw_day(char* str, uint16_t x, uint16_t y);

void draw_day_small(char* str, uint16_t x, uint16_t y);

void draw_weather_code(uint8_t code, uint16_t x, uint16_t y);

void draw_weather_code_small(uint8_t code, uint16_t x, uint16_t y);

uint8_t draw_find_current_day_index(char* current_day);

void draw_startup();

void draw_no_wifi();