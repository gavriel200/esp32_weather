#include <stdint.h>

void epd_init();

void epd_write_fill(uint8_t bw_byte);

void epd_write_screen(const uint8_t* buf);

void epd_write_block(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                     const uint8_t* buf);

void epd_clean_screen();

void epd_refresh_screen();