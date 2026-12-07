#ifndef DRIVERS_ST7735_INIT_H
#define DRIVERS_ST7735_INIT_H

#include <stdint.h>

typedef struct {
    uint8_t cmd;
    uint8_t delay_ms;
    uint8_t len;
    uint8_t data[4];
} st7735_cmd_t;

#define ST7735_SWRESET 0x01
#define ST7735_SLPOUT  0x11
#define ST7735_INVOFF  0x20
#define ST7735_INVON   0x21
#define ST7735_MADCTL  0x36
#define ST7735_COLMOD  0x3A
#define ST7735_CASET   0x2A
#define ST7735_RASET   0x2B
#define ST7735_NORON   0x13
#define ST7735_DISPON  0x29

#define ST7735_MADCTL_PORTRAIT 0x00

static const st7735_cmd_t st7735_init_seq[] = {
    { ST7735_SWRESET, 150, 0, { 0 } },
    { ST7735_SLPOUT, 120, 0, { 0 } },
    { ST7735_COLMOD, 0, 1, { 0x05 } },
    { ST7735_MADCTL, 0, 1, { ST7735_MADCTL_PORTRAIT } },
    { 0xC0, 0, 2, { 0x0A, 0x02 } },
    { 0xC1, 0, 1, { 0x02 } },
    { 0xC5, 0, 2, { 0x2B, 0x2E } },
    { 0xC7, 0, 1, { 0x40 } },
    { 0x2A, 0, 4, { 0x00, 0x00, 0x00, 0x7F } },
    { 0x2B, 0, 4, { 0x00, 0x00, 0x00, 0x9F } },
    { ST7735_NORON, 0, 0, { 0 } },
    { ST7735_DISPON, 100, 0, { 0 } },
};

#define ST7735_INIT_SEQ_LEN (sizeof(st7735_init_seq) / sizeof(st7735_init_seq[0]))

#endif
