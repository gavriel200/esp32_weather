#include "epd.h"

#include "esp_log.h"
#include "gpio.h"
#include "spi.h"

#define EPD_WIDTH 400
#define EPD_HEIGHT 300
#define EPD_BYTES (EPD_WIDTH * EPD_HEIGHT / 8) /* 15 000 bytes */

#define CMD_DRIVER_OUTPUT_CTRL 0x01
#define CMD_DATA_ENTRY_MODE 0x11
#define CMD_SW_RESET 0x12
#define CMD_TEMP_SENSOR_CTRL 0x18
#define CMD_MASTER_ACTIVATION 0x20
#define CMD_DISP_UPDATE_CTRL2 0x22
#define CMD_WRITE_BW_RAM 0x24
#define CMD_WRITE_RED_RAM 0x26
#define CMD_BORDER_WAVEFORM 0x3C
#define CMD_SET_RAM_X_ADDR 0x44
#define CMD_SET_RAM_Y_ADDR 0x45
#define CMD_AUTO_WRITE_BW_RAM 0x46
#define CMD_AUTO_WRITE_RED_RAM 0x47
#define CMD_SET_RAM_X_COUNTER 0x4E
#define CMD_SET_RAM_Y_COUNTER 0x4F

static const char* TAG = "edp";

void epd_init() {
  /* Software Reset — clears all registers to default */
  spi_write_command(CMD_SW_RESET);
  wait_busy();

  /* Driver Output Control: 300 gate lines (= 299 + 1), GD=0, SM=0, TB=0 */
  spi_write_command(CMD_DRIVER_OUTPUT_CTRL);
  spi_write_data(0x2B); /* (300-1) low  byte = 0x012B & 0xFF */
  spi_write_data(0x01); /* (300-1) high byte */
  spi_write_data(0x00); /* GD=0, SM=0, TB=0 */

  /* Data Entry Mode: X increment, Y increment → left-to-right, top-to-bottom */
  spi_write_command(CMD_DATA_ENTRY_MODE);
  spi_write_data(0x03);

  /* Border waveform: keep border white during refresh */
  spi_write_command(CMD_BORDER_WAVEFORM);
  spi_write_data(0x05);

  /* Use internal temperature sensor */
  spi_write_command(CMD_TEMP_SENSOR_CTRL);
  spi_write_data(0x80);

  /* Load waveform LUT from OTP using internal temperature sensor */
  spi_write_command(CMD_DISP_UPDATE_CTRL2);
  spi_write_data(0xB1); /* Enable temp sensing + load OTP LUT */
  spi_write_command(CMD_MASTER_ACTIVATION);
  wait_busy();
}

void epd_set_full_window() {
  /* Set RAM X address window: bytes 0 – 49  (pixels 0 – 399)
     Each byte holds 8 pixels, so XEnd = (400/8) - 1 = 49 = 0x31 */
  spi_write_command(CMD_SET_RAM_X_ADDR);
  spi_write_data(0x00); /* XStart = 0 */
  spi_write_data(0x31); /* XEnd   = 49 */

  /* Set RAM Y address window: rows 0 – 299
     Two bytes little-endian: 299 = 0x012B → low=0x2B high=0x01 */
  spi_write_command(CMD_SET_RAM_Y_ADDR);
  spi_write_data(0x00); /* YStart low  */
  spi_write_data(0x00); /* YStart high */
  spi_write_data(0x2B); /* YEnd   low  (299) */
  spi_write_data(0x01); /* YEnd   high */

  /* Set RAM address counters to top-left corner before writing pixels */
  spi_write_command(CMD_SET_RAM_X_COUNTER);
  spi_write_data(0x00); /* X counter = 0 */

  spi_write_command(CMD_SET_RAM_Y_COUNTER);
  spi_write_data(0x00); /* Y counter low  = 0 */
  spi_write_data(0x00); /* Y counter high = 0 */
}

void refresh_screen() {
  epd_set_full_window();

  spi_write_command(CMD_WRITE_RED_RAM);
  gpio_data();
  for (int i = 0; i < EPD_BYTES; i++) {
    spi_write_byte(0x00); /* 0x00 = no red pixels */
  }

  spi_write_command(CMD_DISP_UPDATE_CTRL2);
  spi_write_data(0xF7);
  spi_write_command(CMD_MASTER_ACTIVATION);
  wait_busy();
}

void epd_write_fill(uint8_t fill_byte) {
  epd_set_full_window();

  spi_write_command(CMD_WRITE_BW_RAM);
  gpio_data();
  for (int i = 0; i < EPD_BYTES; i++) {
    spi_write_byte(fill_byte);
  }

  refresh_screen();
}

void epd_write_screen(const uint8_t* buf) {
  epd_set_full_window();

  /* Stream the BW buffer pixel-byte by pixel-byte */
  spi_write_command(CMD_WRITE_BW_RAM);
  gpio_data();
  for (int i = 0; i < EPD_BYTES; i++) {
    spi_write_byte(buf[i]);
  }

  refresh_screen();
}

void epd_write_block(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                     const uint8_t* buf) {
  // the width and x must be dividable by 8
  if (x % 8 != 0 || width % 8 != 0) {
    ESP_LOGI(TAG, "x and width needs to be dividable by 8");
    return;
  }

  // check we are not going out of bounds
  if (x + width > EPD_WIDTH || y + height > EPD_HEIGHT) {
    ESP_LOGI(TAG, "going out of bounds");
    return;
  }

  if (height <= 0 || width <= 0) {
    ESP_LOGI(TAG, "height and width needs to be more then 0");
    return;
  }

  // set boundaries
  spi_write_command(CMD_SET_RAM_X_ADDR);
  spi_write_data(x / 8);
  spi_write_data((x + width) / 8 - 1);

  spi_write_command(CMD_SET_RAM_Y_ADDR);
  spi_write_data(y & 0xFF);
  spi_write_data(y >> 8);
  spi_write_data((y + height - 1) & 0xFF);
  spi_write_data((y + height - 1) >> 8);

  // set cursor
  spi_write_command(CMD_SET_RAM_X_COUNTER);
  spi_write_data(x / 8);
  spi_write_command(CMD_SET_RAM_Y_COUNTER);
  spi_write_data(y & 0xff);
  spi_write_data(y >> 8);

  /* Stream the BW buffer pixel-byte by pixel-byte */
  spi_write_command(CMD_WRITE_BW_RAM);
  gpio_data();
  for (int i = 0; i < ((width / 8) * height); i++) {
    spi_write_byte(buf[i]);
  }
}

void epd_clean_screen() { epd_write_fill(0xff); }