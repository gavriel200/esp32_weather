#include "spi.h"

#include "driver/spi_master.h"
#include "gpio.h"

static spi_device_handle_t spi_epd;

void spi_init(void) {
  spi_bus_config_t buscfg = {
      .mosi_io_num = PIN_MOSI,
      .miso_io_num = -1,
      .sclk_io_num = PIN_CLK,
      .quadwp_io_num = -1,
      .quadhd_io_num = -1,
      /* Must be large enough for a full screen transfer.
         15 000; add a margin. */
      .max_transfer_sz = 400 * 300 / 8 + 64,
  };

  spi_device_interface_config_t devcfg = {
      .clock_speed_hz = 4 * 1000 * 1000,  // 4 MHz
      .mode = 0,
      .spics_io_num = PIN_CS,
      .queue_size = 1,
      .flags = SPI_DEVICE_HALFDUPLEX,
  };

  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO));
  ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &devcfg, &spi_epd));

  vTaskDelay(pdMS_TO_TICKS(100));
}

void spi_write_byte(uint8_t data) {
  spi_transaction_t t = {
      .length = 8,  // bits
      .tx_buffer = &data,
  };
  spi_device_transmit(spi_epd, &t);
}

void spi_write_buf(const uint8_t* buf, size_t len) {
  if (!buf || len == 0) return;
  spi_transaction_t t = {
      .length = len * 8,  // bits
      .tx_buffer = buf,
  };
  spi_device_transmit(spi_epd, &t);
}

void spi_write_command(uint8_t cmd) {
  gpio_command();
  spi_write_byte(cmd);
}

void spi_write_data(uint8_t data) {
  gpio_data();
  spi_write_byte(data);
}
