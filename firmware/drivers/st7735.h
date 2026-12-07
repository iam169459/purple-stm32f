#ifndef DRIVERS_ST7735_H
#define DRIVERS_ST7735_H

#include <stdint.h>

#define LCD_W 128
#define LCD_H 160

void lcd_init(void);
void lcd_set_window(int x0, int y0, int x1, int y1);
void lcd_blit_1bpp(const uint8_t* fb, uint16_t fg, uint16_t bg);
void lcd_blit_rgb565(const uint16_t* pix, uint32_t count);
void lcd_backlight(int on);

#endif
