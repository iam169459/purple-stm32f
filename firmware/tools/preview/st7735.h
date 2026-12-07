#ifndef PREVIEW_ST7735_H
#define PREVIEW_ST7735_H

#include <stdint.h>

#define LCD_W 128
#define LCD_H 160

void lcd_blit_1bpp(const uint8_t* fb, uint16_t fg, uint16_t bg);

#endif
