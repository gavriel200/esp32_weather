/*
 * WeAct 4.2" E-Paper (SSD1683) — ESP32 IDF driver
 *
 * Wiring:
 *   SDA  (MOSI) → GPIO 23
 *   SCL  (CLK)  → GPIO 18
 *   CS          → GPIO 5
 *   D/C         → GPIO 15
 *   RES  (RST)  → GPIO 4
 *   BUSY        → GPIO 34
 *
 * Display: 400 x 300, black/white, SSD1683 controller
 *   BW RAM:  1 bit per pixel, 1 = white, 0 = black
 *   Total:   400 * 300 / 8 = 15000 bytes
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* ── Pin definitions ───────────────────────────────────────────────────── */

#define PIN_MOSI 23
#define PIN_CLK 18
#define PIN_CS 5
#define PIN_DC 15
#define PIN_RST 4
#define PIN_BUSY 34

/* ── Display geometry ──────────────────────────────────────────────────── */

#define EPD_WIDTH 400
#define EPD_HEIGHT 300
#define EPD_BYTES (EPD_WIDTH * EPD_HEIGHT / 8) /* 15 000 bytes */

/* ── SSD1683 command bytes ─────────────────────────────────────────────── */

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

static const char* TAG = "epaper";
static spi_device_handle_t spi_epd;

/* ═══════════════════════════════════════════════════════════════════════════
 *  Low-level SPI / GPIO helpers
 * ═══════════════════════════════════════════════════════════════════════════
 */

static void spi_write_byte(uint8_t data) {
  spi_transaction_t t = {
      .length = 8, /* bits */
      .tx_buffer = &data,
  };
  spi_device_transmit(spi_epd, &t);
}

/*
 * Write a buffer of arbitrary length.
 * max_transfer_sz is set to EPD_BYTES + 64 so this is always safe.
 */
static void spi_write_buf(const uint8_t* buf, size_t len) {
  if (!buf || len == 0) return;
  spi_transaction_t t = {
      .length = len * 8, /* bits */
      .tx_buffer = buf,
  };
  spi_device_transmit(spi_epd, &t);
}

/* Send a command byte: pull DC low before the byte */
void spi_write_command(uint8_t cmd) {
  gpio_set_level(PIN_DC, 0);
  spi_write_byte(cmd);
}

/* Send a data byte: pull DC high before the byte */
void spi_write_data(uint8_t data) {
  gpio_set_level(PIN_DC, 1);
  spi_write_byte(data);
}

/* Wait until BUSY goes LOW (display is idle) */
void wait_busy(void) {
  /* BUSY = 1 → controller is busy; BUSY = 0 → ready */
  while (gpio_get_level(PIN_BUSY) == 1) {
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

/* ═══════════════════════════════════════════════════════════════════════════
 *  Driver initialisation
 * ═══════════════════════════════════════════════════════════════════════════
 */

void init_drivers(void) {
  /* ── SPI bus ── */
  spi_bus_config_t buscfg = {
      .mosi_io_num = PIN_MOSI,
      .miso_io_num = -1, /* not used */
      .sclk_io_num = PIN_CLK,
      .quadwp_io_num = -1,
      .quadhd_io_num = -1,
      /* Must be large enough for a full screen transfer.
         EPD_BYTES = 15 000; add a margin. */
      .max_transfer_sz = EPD_BYTES + 64,
  };

  /* ── SPI device ── */
  spi_device_interface_config_t devcfg = {
      .clock_speed_hz = 4 * 1000 * 1000, /* 4 MHz — safe starting point */
      .mode = 0,                         /* CPOL=0, CPHA=0 */
      .spics_io_num = PIN_CS,
      .queue_size = 1,
      /* SSD1683 is write-only from the MCU side in normal use */
      .flags = SPI_DEVICE_HALFDUPLEX,
  };

  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO));
  ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &devcfg, &spi_epd));

  /* ── Output pins: DC and RST ── */
  gpio_config_t out_conf = {
      .pin_bit_mask = (1ULL << PIN_DC) | (1ULL << PIN_RST),
      .mode = GPIO_MODE_OUTPUT,
      .pull_up_en = GPIO_PULLUP_DISABLE,
      .pull_down_en = GPIO_PULLDOWN_DISABLE,
      .intr_type = GPIO_INTR_DISABLE,
  };
  gpio_config(&out_conf);

  /* ── Input pin: BUSY ── */
  gpio_config_t in_conf = {
      .pin_bit_mask = (1ULL << PIN_BUSY),
      .mode = GPIO_MODE_INPUT,
      .pull_up_en = GPIO_PULLUP_DISABLE, /* display drives this line */
      .pull_down_en = GPIO_PULLDOWN_DISABLE,
      .intr_type = GPIO_INTR_DISABLE,
  };
  gpio_config(&in_conf);

  /* Start with RST and DC in known states */
  gpio_set_level(PIN_RST, 1);
  gpio_set_level(PIN_DC, 0);

  vTaskDelay(pdMS_TO_TICKS(100));
}

/* Hardware reset pulse: RST goes low for ~2 ms then back high */
void hw_reset(void) {
  gpio_set_level(PIN_RST, 1);
  vTaskDelay(pdMS_TO_TICKS(20));

  gpio_set_level(PIN_RST, 0);
  vTaskDelay(pdMS_TO_TICKS(2));

  gpio_set_level(PIN_RST, 1);
  vTaskDelay(pdMS_TO_TICKS(20));

  wait_busy();
}

/* ═══════════════════════════════════════════════════════════════════════════
 *  Display configuration (run once after each reset / wake-up)
 * ═══════════════════════════════════════════════════════════════════════════
 */

/*
 * Set the RAM window and addressing direction.
 * Must be called before writing any pixel data.
 */
static void epd_set_window(void) {
  /* Data Entry Mode: X increment, Y increment → left-to-right, top-to-bottom */
  spi_write_command(CMD_DATA_ENTRY_MODE);
  spi_write_data(0x03);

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

/*
 * Full initialisation sequence for the SSD1683.
 * Mirrors the reference sequence from the datasheet section 9.1.
 */
static void epd_init_sequence(void) {
  /* Software Reset — clears all registers to default */
  spi_write_command(CMD_SW_RESET);
  wait_busy();

  /* Driver Output Control: 300 gate lines (= 299 + 1), GD=0, SM=0, TB=0 */
  spi_write_command(CMD_DRIVER_OUTPUT_CTRL);
  spi_write_data(0x2B); /* (300-1) low  byte = 0x012B & 0xFF */
  spi_write_data(0x01); /* (300-1) high byte */
  spi_write_data(0x00); /* GD=0, SM=0, TB=0 */

  /* Set full-screen window and cursor */
  epd_set_window();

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

/* ═══════════════════════════════════════════════════════════════════════════
 *  Pixel-level operations
 * ═══════════════════════════════════════════════════════════════════════════
 */

/*
 * Fill the BW RAM entirely with one byte value and trigger a full refresh.
 *
 *   fill_byte = 0xFF  →  all white  (bit 1 = white on SSD1683)
 *   fill_byte = 0x00  →  all black  (bit 0 = black)
 *   fill_byte = 0xAA  →  checkerboard
 *   fill_byte = 0x55  →  inverse checkerboard
 *
 * The red RAM (0x26) is filled with 0x00 (no red) so only BW RAM matters.
 */
static void epd_fill_and_refresh(uint8_t fill_byte) {
  /* Reset the RAM cursor to (0,0) before writing */
  spi_write_command(CMD_SET_RAM_X_COUNTER);
  spi_write_data(0x00);
  spi_write_command(CMD_SET_RAM_Y_COUNTER);
  spi_write_data(0x00);
  spi_write_data(0x00);

  /* Write BW RAM — 15 000 bytes */
  spi_write_command(CMD_WRITE_BW_RAM);
  gpio_set_level(PIN_DC, 1); /* data mode for the bulk transfer */
  for (int i = 0; i < EPD_BYTES; i++) {
    spi_write_byte(fill_byte);
  }

  /* Clear red RAM so no red pixels interfere (0x00 = no red) */
  spi_write_command(CMD_SET_RAM_X_COUNTER);
  spi_write_data(0x00);
  spi_write_command(CMD_SET_RAM_Y_COUNTER);
  spi_write_data(0x00);
  spi_write_data(0x00);

  spi_write_command(CMD_WRITE_RED_RAM);
  gpio_set_level(PIN_DC, 1);
  for (int i = 0; i < EPD_BYTES; i++) {
    spi_write_byte(0x00); /* 0x00 = no red pixels */
  }

  /* Full refresh sequence:
     0xF7 = enable clock, enable analog, display update, disable analog, disable
     clock */
  spi_write_command(CMD_DISP_UPDATE_CTRL2);
  spi_write_data(0xF7);
  spi_write_command(CMD_MASTER_ACTIVATION);
  wait_busy(); /* wait for refresh to complete (~3 s) */
}

/*
 * Alternative: use the hardware auto-fill command (faster, simpler).
 * 0x46 fills BW RAM; 0x47 fills red RAM.
 * Kept here as a reference — epd_fill_and_refresh() above is the reliable path.
 */
static void epd_auto_fill_and_refresh(uint8_t bw_byte, uint8_t red_byte) {
  spi_write_command(CMD_AUTO_WRITE_BW_RAM);
  spi_write_data(bw_byte);
  wait_busy();

  spi_write_command(CMD_AUTO_WRITE_RED_RAM);
  spi_write_data(red_byte);
  wait_busy();

  spi_write_command(CMD_DISP_UPDATE_CTRL2);
  spi_write_data(0xF7);
  spi_write_command(CMD_MASTER_ACTIVATION);
  wait_busy();
}

/*
 * Write a full-screen pixel buffer to BW RAM and trigger a refresh.
 *
 * buf  : exactly EPD_BYTES (15 000) bytes.
 *        Each byte holds 8 horizontal pixels, MSB first (leftmost pixel).
 *        Bit = 1 → white,  bit = 0 → black.
 *
 * Layout in memory:
 *   buf[0]       = pixels (0,0)..(7,0)     — row 0, columns 0-7
 *   buf[1]       = pixels (8,0)..(15,0)    — row 0, columns 8-15
 *   …
 *   buf[49]      = pixels (392,0)..(399,0) — row 0, columns 392-399
 *   buf[50]      = pixels (0,1)..(7,1)     — row 1, columns 0-7
 *   …
 *   buf[14999]   = pixels (392,299)..(399,299)
 *
 * To set pixel (x, y):
 *   byte index  = y * (EPD_WIDTH / 8) + x / 8
 *   bit  mask   = 0x80 >> (x % 8)
 *   white: buf[idx] |=  mask
 *   black: buf[idx] &= ~mask
 */
static void epd_write_pixels(const uint8_t* buf) {
  /* Reset cursor to (0,0) */
  spi_write_command(CMD_SET_RAM_X_COUNTER);
  spi_write_data(0x00);
  spi_write_command(CMD_SET_RAM_Y_COUNTER);
  spi_write_data(0x00);
  spi_write_data(0x00);

  /* Stream the BW buffer pixel-byte by pixel-byte */
  spi_write_command(CMD_WRITE_BW_RAM);
  gpio_set_level(PIN_DC, 1);
  for (int i = 0; i < EPD_BYTES; i++) {
    spi_write_byte(buf[i]);
  }

  /* Clear red RAM (no red pixels) */
  spi_write_command(CMD_SET_RAM_X_COUNTER);
  spi_write_data(0x00);
  spi_write_command(CMD_SET_RAM_Y_COUNTER);
  spi_write_data(0x00);
  spi_write_data(0x00);

  spi_write_command(CMD_WRITE_RED_RAM);
  gpio_set_level(PIN_DC, 1);
  for (int i = 0; i < EPD_BYTES; i++) {
    spi_write_byte(0x00);
  }

  /* Full refresh */
  spi_write_command(CMD_DISP_UPDATE_CTRL2);
  spi_write_data(0xF7);
  spi_write_command(CMD_MASTER_ACTIVATION);
  wait_busy();
}

static void epd_write_block(uint16_t x, uint16_t y, uint16_t hight,
                            uint16_t width, const uint8_t* buf) {
  /* Reset cursor to (0,0) */
  spi_write_command(CMD_SET_RAM_X_COUNTER);
  spi_write_data(0x00);
  spi_write_command(CMD_SET_RAM_Y_COUNTER);
  spi_write_data(0x00);
  spi_write_data(0x00);

  /* Stream the BW buffer pixel-byte by pixel-byte */
  spi_write_command(CMD_WRITE_BW_RAM);
  gpio_set_level(PIN_DC, 1);
  for (int i = 0; i < EPD_BYTES; i++) {
    spi_write_byte(buf[i]);
  }

  /* Clear red RAM (no red pixels) */
  spi_write_command(CMD_SET_RAM_X_COUNTER);
  spi_write_data(0x00);
  spi_write_command(CMD_SET_RAM_Y_COUNTER);
  spi_write_data(0x00);
  spi_write_data(0x00);

  spi_write_command(CMD_WRITE_RED_RAM);
  gpio_set_level(PIN_DC, 1);
  for (int i = 0; i < EPD_BYTES; i++) {
    spi_write_byte(0x00);
  }

  /* Full refresh */
  spi_write_command(CMD_DISP_UPDATE_CTRL2);
  spi_write_data(0xF7);
  spi_write_command(CMD_MASTER_ACTIVATION);
  wait_busy();
}

/* ═══════════════════════════════════════════════════════════════════════════
 *  Entry point
 * ═══════════════════════════════════════════════════════════════════════════
 */

void app_main(void) {
  ESP_LOGI(TAG, "Initialising drivers");
  init_drivers();

  ESP_LOGI(TAG, "Hardware reset");
  hw_reset();

  ESP_LOGI(TAG, "Display init sequence");
  epd_init_sequence();

  /* ── Step 1: Clear the screen to all-white ── */
  ESP_LOGI(TAG, "Clearing screen to white");
  epd_fill_and_refresh(0xFF); /* 0xFF = all white */

  ESP_LOGI(TAG, "Waiting 3 seconds");
  vTaskDelay(pdMS_TO_TICKS(3000));

  /* ── Step 2: Toggle black / white a few times ── */
  const uint8_t patterns[] = {
      0x00, /* all black */
      0xFF, /* all white */
      0x00, /* all black */
      0xFF, /* all white */
  };

  for (int i = 0; i < (int)(sizeof(patterns) / sizeof(patterns[0])); i++) {
    const char* label = (patterns[i] == 0xFF) ? "white" : "black";
    ESP_LOGI(TAG, "Filling screen: %s", label);
    epd_fill_and_refresh(patterns[i]);
    vTaskDelay(pdMS_TO_TICKS(2000));
  }

  /* ── Step 3: Per-pixel demo using epd_write_pixels() ── */
  ESP_LOGI(TAG, "Per-pixel demo");

  /*
   * Allocate a frame buffer on the heap (15 000 bytes — too big for stack).
   * Fill it pixel by pixel to draw a simple pattern:
   *   - white background
   *   - black border (1 pixel wide)
   *   - black diagonal line from top-left to bottom-right
   */
  uint8_t* fb = malloc(EPD_BYTES);
  if (fb) {
    /* Start with all-white */
    memset(fb, 0xFF, EPD_BYTES);

    for (int y = 0; y < EPD_HEIGHT; y++) {
      for (int x = 0; x < EPD_WIDTH; x++) {
        bool black = false;

        /* 1-pixel border */
        if (x == 0 || x == EPD_WIDTH - 1 || y == 0 || y == EPD_HEIGHT - 1) {
          black = true;
        }

        /* Diagonal line (scale x to match y range) */
        if (x == (y * EPD_WIDTH / EPD_HEIGHT)) {
          black = true;
        }

        if (black) {
          int idx = y * (EPD_WIDTH / 8) + x / 8;
          int bit = 0x80 >> (x % 8);
          fb[idx] &= ~bit; /* clear bit = black */
        }
      }
    }

    epd_write_pixels(fb);
    free(fb);
  }

  ESP_LOGI(TAG, "Done.");
  /* The display holds its image with no power needed — nothing more to do */
}