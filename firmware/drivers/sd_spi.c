#include "../include/stm32f411.h"
#include "sd_spi.h"
#include "spi.h"
#include "../src/system.h"

#define SD_CS_PORT GPIOB
#define SD_CS_PIN  6

#define CMD0   0
#define CMD8   8
#define CMD9   9
#define CMD16  16
#define CMD17  17
#define CMD24  24
#define CMD55  55
#define CMD58  58
#define ACMD41 41

static uint8_t g_type;

static void cs_low(void) { gpio_clear(SD_CS_PORT, SD_CS_PIN); }
static void cs_high(void) { gpio_set(SD_CS_PORT, SD_CS_PIN); }

static uint8_t crc7(const uint8_t* data, unsigned n) {
    uint8_t crc = 0;
    for (unsigned i = 0; i < n; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x12) : (uint8_t)(crc << 1);
    }
    return (uint8_t)(crc | 1);
}

static void sd_spi_release(void) {
    spi1_xfer(0xFF);
    cs_high();
    spi1_xfer(0xFF);
}

static uint8_t send_cmd(uint8_t cmd, uint32_t arg) {
    uint8_t frame[6];
    frame[0] = (uint8_t)(cmd | 0x40);
    frame[1] = (uint8_t)(arg >> 24);
    frame[2] = (uint8_t)(arg >> 16);
    frame[3] = (uint8_t)(arg >> 8);
    frame[4] = (uint8_t)arg;
    frame[5] = crc7(frame, 5);
    cs_low();
    for (unsigned tries = 0; tries < 256; tries++) {
        if (spi1_xfer(0xFF) == 0xFF) break;
    }
    for (unsigned i = 0; i < 6; i++) spi1_xfer(frame[i]);
    for (unsigned tries = 0; tries < 16; tries++) {
        uint8_t r = spi1_xfer(0xFF);
        if (!(r & 0x80)) return r;
    }
    return 0xFF;
}

static int wait_ready(uint32_t timeout_ms) {
    uint32_t start = millis();
    do {
        if (spi1_xfer(0xFF) == 0xFF) return 1;
    } while (millis() - start < timeout_ms);
    return 0;
}

static int read_data_block(uint8_t* buf) {
    uint32_t start = millis();
    uint8_t tok;
    do {
        tok = spi1_xfer(0xFF);
        if (millis() - start > 200) return 0;
    } while (tok == 0xFF);
    if (tok != 0xFE) return 0;
    for (unsigned i = 0; i < SD_BLOCK_SIZE; i++) buf[i] = spi1_xfer(0xFF);
    spi1_xfer(0xFF);
    spi1_xfer(0xFF);
    return 1;
}

SdStatus sd_init(void) {
    gpio_mode(SD_CS_PORT, SD_CS_PIN, GPIO_MODE_OUTPUT, GPIO_OTYPE_PP, GPIO_OSPEED_LOW, GPIO_PULL_UP);
    cs_high();
    g_type = 0;

    for (unsigned i = 0; i < 80; i++) spi1_xfer(0xFF);

    uint32_t start = millis();
    uint8_t r;
    do {
        r = send_cmd(CMD0, 0);
        if (millis() - start > 500) { sd_spi_release(); return SD_NO_CARD; }
    } while (r != 0x01);
    sd_spi_release();

    uint8_t ocr[4];
    uint8_t sdv2 = 0;
    r = send_cmd(CMD8, 0x1AA);
    if (r == 0x01) {
        for (unsigned i = 0; i < 4; i++) ocr[i] = spi1_xfer(0xFF);
        sd_spi_release();
        if (ocr[2] == 0x01 && ocr[3] == 0xAA) sdv2 = 1;
    } else {
        sd_spi_release();
    }

    start = millis();
    for (;;) {
        send_cmd(CMD55, 0);
        r = send_cmd(ACMD41, sdv2 ? 0x40000000 : 0);
        sd_spi_release();
        if (r == 0x00) break;
        if (millis() - start > 1000) return SD_NO_CARD;
    }

    if (sdv2) {
        r = send_cmd(CMD58, 0);
        if (r == 0x00) {
            for (unsigned i = 0; i < 4; i++) ocr[i] = spi1_xfer(0xFF);
            sd_spi_release();
            if (ocr[1] & 0x40) g_type = 2;
        } else {
            sd_spi_release();
        }
    }

    r = send_cmd(CMD16, SD_BLOCK_SIZE);
    sd_spi_release();
    if (r != 0x00) return SD_ERROR;
    return SD_OK;
}

int sd_present(void) { return g_type != 0 || send_cmd(CMD0, 0) != 0xFF; }

SdStatus sd_read_block(uint32_t lba, uint8_t* buf) {
    if (g_type < 2) lba *= SD_BLOCK_SIZE;
    if (send_cmd(CMD17, lba) != 0x00) { sd_spi_release(); return SD_ERROR; }
    int ok = read_data_block(buf);
    sd_spi_release();
    return ok ? SD_OK : SD_TIMEOUT;
}

SdStatus sd_write_block(uint32_t lba, const uint8_t* buf) {
    if (g_type < 2) lba *= SD_BLOCK_SIZE;
    if (send_cmd(CMD24, lba) != 0x00) { sd_spi_release(); return SD_ERROR; }
    spi1_xfer(0xFF);
    spi1_xfer(0xFE);
    for (unsigned i = 0; i < SD_BLOCK_SIZE; i++) spi1_xfer(buf[i]);
    spi1_xfer(0xFF);
    spi1_xfer(0xFF);
    uint8_t r = spi1_xfer(0xFF);
    if (!wait_ready(300)) { sd_spi_release(); return SD_TIMEOUT; }
    sd_spi_release();
    return (r & 0x1F) == 0x05 ? SD_OK : SD_ERROR;
}
