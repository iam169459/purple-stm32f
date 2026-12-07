#include "../include/stm32f411.h"
#include "st7735.h"
#include "spi.h"
#include "../src/system.h"

#define LCD_CS_PORT  GPIOA
#define LCD_CS_PIN   4
#define LCD_DC_PORT  GPIOB
#define LCD_DC_PIN   0
#define LCD_RST_PORT GPIOB
#define LCD_RST_PIN  1
#define LCD_BL_PORT  GPIOB
#define LCD_BL_PIN   10

static void lcd_cmd(uint8_t c) {
    gpio_clear(LCD_DC_PORT, LCD_DC_PIN);
    gpio_clear(LCD_CS_PORT, LCD_CS_PIN);
    spi1_xfer(c);
    gpio_set(LCD_CS_PORT, LCD_CS_PIN);
}

static void lcd_data(uint8_t d) {
    gpio_set(LCD_DC_PORT, LCD_DC_PIN);
    gpio_clear(LCD_CS_PORT, LCD_CS_PIN);
    spi1_xfer(d);
    gpio_set(LCD_CS_PORT, LCD_CS_PIN);
}

static void lcd_rst(int on) { gpio_write(LCD_RST_PORT, LCD_RST_PIN, on); }

void lcd_backlight(int on) { gpio_write(LCD_BL_PORT, LCD_BL_PIN, on); }

void lcd_init(void) {
    gpio_mode(LCD_CS_PORT, LCD_CS_PIN, GPIO_MODE_OUTPUT, GPIO_OTYPE_PP, GPIO_OSPEED_HIGH, GPIO_PULL_NONE);
    gpio_mode(LCD_DC_PORT, LCD_DC_PIN, GPIO_MODE_OUTPUT, GPIO_OTYPE_PP, GPIO_OSPEED_HIGH, GPIO_PULL_NONE);
    gpio_mode(LCD_RST_PORT, LCD_RST_PIN, GPIO_MODE_OUTPUT, GPIO_OTYPE_PP, GPIO_OSPEED_LOW, GPIO_PULL_NONE);
    gpio_mode(LCD_BL_PORT, LCD_BL_PIN, GPIO_MODE_OUTPUT, GPIO_OTYPE_PP, GPIO_OSPEED_LOW, GPIO_PULL_NONE);
    gpio_set(LCD_CS_PORT, LCD_CS_PIN);
    lcd_rst(0);
    delay_ms(50);
    lcd_rst(1);
    delay_ms(120);

    lcd_cmd(0x01);
    delay_ms(150);
    lcd_cmd(0x11);
    delay_ms(120);
    lcd_cmd(0x3A);
    lcd_data(0x05);
    lcd_cmd(0x36);
    lcd_data(0x60);
    lcd_cmd(0xC0);
    lcd_data(0x0A);
    lcd_data(0x02);
    lcd_cmd(0xC1);
    lcd_data(0x02);
    lcd_cmd(0xC5);
    lcd_data(0x2B);
    lcd_data(0x2E);
    lcd_cmd(0xC7);
    lcd_data(0x40);
    lcd_cmd(0x2A);
    lcd_data(0x00);
    lcd_data(0x00);
    lcd_data(0x00);
    lcd_data(0x7F);
    lcd_cmd(0x2B);
    lcd_data(0x00);
    lcd_data(0x00);
    lcd_data(0x00);
    lcd_data(0x9F);
    lcd_cmd(0x29);
}

void lcd_set_window(int x0, int y0, int x1, int y1) {
    lcd_cmd(0x2A);
    lcd_data((uint8_t)(x0 >> 8));
    lcd_data((uint8_t)x0);
    lcd_data((uint8_t)(x1 >> 8));
    lcd_data((uint8_t)x1);
    lcd_cmd(0x2B);
    lcd_data((uint8_t)(y0 >> 8));
    lcd_data((uint8_t)y0);
    lcd_data((uint8_t)(y1 >> 8));
    lcd_data((uint8_t)y1);
    lcd_cmd(0x2C);
}

void lcd_blit_1bpp(const uint8_t* fb, uint16_t fg, uint16_t bg) {
    lcd_set_window(0, 0, LCD_W - 1, LCD_H - 1);
    gpio_set(LCD_DC_PORT, LCD_DC_PIN);
    gpio_clear(LCD_CS_PORT, LCD_CS_PIN);
    for (int y = 0; y < LCD_H; y++) {
        const uint8_t* row = fb + (uint32_t)y * (LCD_W / 8);
        uint8_t line[LCD_W * 2];
        for (int x = 0; x < LCD_W; x++) {
            int bit = (row[x >> 3] >> (7 - (x & 7))) & 1;
            uint16_t c = bit ? fg : bg;
            line[x * 2] = (uint8_t)(c >> 8);
            line[x * 2 + 1] = (uint8_t)c;
        }
        spi1_write(line, sizeof(line));
    }
    gpio_set(LCD_CS_PORT, LCD_CS_PIN);
}

void lcd_blit_rgb565(const uint16_t* pix, uint32_t count) {
    gpio_set(LCD_DC_PORT, LCD_DC_PIN);
    gpio_clear(LCD_CS_PORT, LCD_CS_PIN);
    for (uint32_t i = 0; i < count; i++) {
        spi1_xfer((uint8_t)(pix[i] >> 8));
        spi1_xfer((uint8_t)pix[i]);
    }
    gpio_set(LCD_CS_PORT, LCD_CS_PIN);
}
