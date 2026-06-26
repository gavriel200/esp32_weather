#include <stdint.h>
#include <string.h>

void spi_init(void);

void spi_write_byte(uint8_t data);

void spi_write_buf(const uint8_t* buf, size_t len);

void spi_write_command(uint8_t cmd);

void spi_write_data(uint8_t data);