#include "sim_hw.h"
#include "sim_stm32.h"
#include "sim_firmware.h"
#include "drivers/spi.h"
#include "drivers/st7735.h"
#include "drivers/uart.h"
#include "drivers/input.h"
#include "src/system.h"
#include "engine/storage.h"
#include <stdio.h>
#include <string.h>

GPIO_TypeDef sim_gpio_a;
GPIO_TypeDef sim_gpio_b;
GPIO_TypeDef sim_gpio_c;
RCC_TypeDef sim_rcc;
uint32_t SystemCoreClock = 48000000;

static int g_storage_ready;

typedef struct {
    int cs;
    int dc;
    int rst;
    int backlight;
    int spi_initialized;
    uint32_t spi_bytes;
    uint32_t ticks;
    int reset_count;
    int display_on;
    int inverted;
    uint8_t madctl;
    uint8_t colmod;
    uint8_t cmd;
    uint8_t data[4];
    unsigned data_len;
    unsigned data_expected;
    int ram_write;
    int pixel_high;
    uint8_t pixel_msb;
    int x0;
    int y0;
    int x1;
    int y1;
    int cursor_x;
    int cursor_y;
    uint16_t framebuffer[LCD_W * LCD_H];
} SimPanel;

static SimPanel g_panel;

static void panel_reset(void) {
    g_panel.display_on = 0;
    g_panel.inverted = 0;
    g_panel.madctl = 0;
    g_panel.colmod = 0;
    g_panel.cmd = 0;
    g_panel.data_len = 0;
    g_panel.data_expected = 0;
    g_panel.ram_write = 0;
    g_panel.pixel_high = 0;
    g_panel.x0 = 0;
    g_panel.y0 = 0;
    g_panel.x1 = LCD_W - 1;
    g_panel.y1 = LCD_H - 1;
    g_panel.cursor_x = 0;
    g_panel.cursor_y = 0;
    g_panel.reset_count++;
    memset(g_panel.framebuffer, 0, sizeof(g_panel.framebuffer));
}

void sim_reset(void) {
    memset(&g_panel, 0, sizeof(g_panel));
    memset(&sim_gpio_a, 0, sizeof(sim_gpio_a));
    memset(&sim_gpio_b, 0, sizeof(sim_gpio_b));
    memset(&sim_gpio_c, 0, sizeof(sim_gpio_c));
    memset(&sim_rcc, 0, sizeof(sim_rcc));
    g_storage_ready = 0;
    g_panel.cs = 1;
    g_panel.rst = 1;
    g_panel.x1 = LCD_W - 1;
    g_panel.y1 = LCD_H - 1;
    sim_gpio_b.IDR |= 0xFUL << 12;
    sim_gpio_b.ODR |= 0xFUL << 12;
}

void sim_gpio_mode(GPIO_TypeDef* p, unsigned pin, unsigned mode,
                   unsigned otype, unsigned ospeed, unsigned pull) {
    p->MODER = (p->MODER & ~(3UL << (pin * 2))) | ((uint32_t)mode << (pin * 2));
    p->OSPEEDR = (p->OSPEEDR & ~(3UL << (pin * 2))) | ((uint32_t)ospeed << (pin * 2));
    p->OTYPER = (p->OTYPER & ~(1UL << pin)) | ((uint32_t)otype << pin);
    p->PUPDR = (p->PUPDR & ~(3UL << (pin * 2))) | ((uint32_t)pull << (pin * 2));
    if (mode == GPIO_MODE_INPUT) {
        if (pull == GPIO_PULL_UP) p->IDR |= 1UL << pin;
        if (pull == GPIO_PULL_DOWN) p->IDR &= ~(1UL << pin);
    }
}

void sim_gpio_af(GPIO_TypeDef* p, unsigned pin, unsigned af) {
    if (pin < 8) p->AFRL = (p->AFRL & ~(0xFUL << (pin * 4))) | ((uint32_t)af << (pin * 4));
    else p->AFRH = (p->AFRH & ~(0xFUL << ((pin - 8) * 4))) | ((uint32_t)af << ((pin - 8) * 4));
}

void sim_gpio_write(GPIO_TypeDef* p, unsigned pin, int v) {
    uint32_t mask = 1UL << pin;
    if (v) {
        p->ODR |= mask;
        p->IDR |= mask;
    } else {
        p->ODR &= ~mask;
        p->IDR &= ~mask;
    }
    if (p == GPIOA && pin == 4) g_panel.cs = v;
    if (p == GPIOB && pin == 1) g_panel.dc = v;
    if (p == GPIOB && pin == 0) {
        if (g_panel.rst && !v) panel_reset();
        g_panel.rst = v;
    }
    if (p == GPIOB && pin == 2) g_panel.backlight = v;
}

int sim_gpio_read(GPIO_TypeDef* p, unsigned pin) {
    return (p->IDR >> pin) & 1UL;
}

static unsigned panel_expected_data(uint8_t cmd) {
    switch (cmd) {
    case 0x2A:
    case 0x2B:
        return 4;
    case 0x36:
    case 0x3A:
    case 0xC1:
    case 0xC7:
        return 1;
    case 0xC0:
    case 0xC5:
        return 2;
    default:
        return 0;
    }
}

static void panel_apply_data(void) {
    switch (g_panel.cmd) {
    case 0x2A:
        g_panel.x0 = (g_panel.data[0] << 8) | g_panel.data[1];
        g_panel.x1 = (g_panel.data[2] << 8) | g_panel.data[3];
        break;
    case 0x2B:
        g_panel.y0 = (g_panel.data[0] << 8) | g_panel.data[1];
        g_panel.y1 = (g_panel.data[2] << 8) | g_panel.data[3];
        break;
    case 0x36:
        g_panel.madctl = g_panel.data[0];
        break;
    case 0x3A:
        g_panel.colmod = g_panel.data[0];
        break;
    default:
        break;
    }
}

static void panel_command(uint8_t cmd) {
    if (cmd == 0x01) panel_reset();
    g_panel.cmd = cmd;
    g_panel.data_len = 0;
    g_panel.data_expected = panel_expected_data(cmd);
    g_panel.ram_write = cmd == 0x2C;
    g_panel.pixel_high = 0;
    switch (cmd) {
    case 0x20:
        g_panel.inverted = 0;
        break;
    case 0x21:
        g_panel.inverted = 1;
        break;
    case 0x28:
        g_panel.display_on = 0;
        break;
    case 0x29:
        g_panel.display_on = 1;
        break;
    case 0x2C:
        g_panel.cursor_x = g_panel.x0;
        g_panel.cursor_y = g_panel.y0;
        break;
    default:
        break;
    }
}

static void panel_advance(void) {
    if (g_panel.x1 < g_panel.x0 || g_panel.y1 < g_panel.y0) return;
    g_panel.cursor_x++;
    if (g_panel.cursor_x > g_panel.x1) {
        g_panel.cursor_x = g_panel.x0;
        g_panel.cursor_y++;
        if (g_panel.cursor_y > g_panel.y1) g_panel.cursor_y = g_panel.y0;
    }
}

static void panel_pixel_byte(uint8_t b) {
    if (!g_panel.pixel_high) {
        g_panel.pixel_msb = b;
        g_panel.pixel_high = 1;
        return;
    }
    uint16_t color = ((uint16_t)g_panel.pixel_msb << 8) | b;
    g_panel.pixel_high = 0;
    if (g_panel.cursor_x >= 0 && g_panel.cursor_x < LCD_W &&
        g_panel.cursor_y >= 0 && g_panel.cursor_y < LCD_H) {
        g_panel.framebuffer[g_panel.cursor_y * LCD_W + g_panel.cursor_x] = color;
    }
    panel_advance();
}

static void panel_data(uint8_t b) {
    if (g_panel.ram_write) {
        panel_pixel_byte(b);
        return;
    }
    if (!g_panel.data_expected) return;
    if (g_panel.data_len < sizeof(g_panel.data)) g_panel.data[g_panel.data_len++] = b;
    if (g_panel.data_len == g_panel.data_expected) {
        panel_apply_data();
        g_panel.data_len = 0;
        g_panel.cmd = 0;
    }
}

void spi1_init(void) {
    gpio_mode(GPIOA, 5, GPIO_MODE_AF, GPIO_OTYPE_PP, GPIO_OSPEED_HIGH, GPIO_PULL_NONE);
    gpio_mode(GPIOA, 6, GPIO_MODE_AF, GPIO_OTYPE_PP, GPIO_OSPEED_HIGH, GPIO_PULL_UP);
    gpio_mode(GPIOA, 7, GPIO_MODE_AF, GPIO_OTYPE_PP, GPIO_OSPEED_HIGH, GPIO_PULL_NONE);
    gpio_af(GPIOA, 5, GPIO_AF5);
    gpio_af(GPIOA, 6, GPIO_AF5);
    gpio_af(GPIOA, 7, GPIO_AF5);
    g_panel.spi_initialized = 1;
}

uint8_t spi1_xfer(uint8_t b) {
    g_panel.spi_bytes++;
    if (g_panel.spi_initialized && !g_panel.cs && g_panel.rst) {
        if (g_panel.dc) panel_data(b);
        else panel_command(b);
    }
    return 0;
}

void spi1_write(const uint8_t* p, uint32_t len) {
    for (uint32_t i = 0; i < len; i++) spi1_xfer(p[i]);
}

void system_init(void) {
    SystemCoreClock = 48000000;
    g_panel.ticks = 0;
}

void delay_ms(uint32_t ms) { g_panel.ticks += ms; }
uint32_t millis(void) { return g_panel.ticks; }

void uart_init(void) {
    gpio_mode(GPIOA, 2, GPIO_MODE_AF, GPIO_OTYPE_PP, GPIO_OSPEED_HIGH, GPIO_PULL_NONE);
    gpio_mode(GPIOA, 3, GPIO_MODE_AF, GPIO_OTYPE_PP, GPIO_OSPEED_HIGH, GPIO_PULL_UP);
    gpio_af(GPIOA, 2, GPIO_AF7);
    gpio_af(GPIOA, 3, GPIO_AF7);
}

void uart_write(const uint8_t* p, uint32_t len) {
    fwrite(p, 1, len, stdout);
    fflush(stdout);
}

void uart_puts(const char* s) {
    fputs(s, stdout);
    fflush(stdout);
}

int storage_mount(void) {
    g_storage_ready = 1;
    return 1;
}

int storage_ready(void) { return g_storage_ready; }

FatStatus storage_list(FatEntry* out, int* count) {
    if (!g_storage_ready) return FAT_NO_FS;
    if (!out || !count) return FAT_ERROR;
    memset(out, 0, sizeof(FatEntry) * FAT_MAX_FILES);
    snprintf(out[0].name, sizeof(out[0].name), "hello.dfp");
    out[0].size = 32;
    snprintf(out[1].name, sizeof(out[1].name), "note.txt");
    out[1].size = 22;
    *count = 2;
    return FAT_OK;
}

FatStatus storage_open(const char* path, FatFile* f) {
    (void)path;
    (void)f;
    return FAT_NOT_FOUND;
}

FatStatus storage_read(FatFile* f, uint8_t* out, uint32_t len, uint32_t* got) {
    (void)f;
    (void)out;
    (void)len;
    (void)got;
    return FAT_ERROR;
}

int storage_read_all(const char* path, uint8_t* buf, uint32_t cap) {
    static const char hello[] = "clear\ntext 4 20 \"HELLO\"\nflush\nend\n";
    static const char note[] = "Hello from virtual SD\n";
    const char* text = 0;
    if (!g_storage_ready || !path || !buf || !cap) return -1;
    if (!strcmp(path, "hello.dfp")) text = hello;
    else if (!strcmp(path, "note.txt")) text = note;
    else return -1;
    size_t len = strlen(text);
    if (len >= cap) len = cap - 1;
    memcpy(buf, text, len);
    buf[len] = 0;
    return (int)len;
}

void sim_button_set(int button, int pressed) {
    static const unsigned pins[BTN_COUNT] = { 12, 13, 14, 15 };
    if (button < 0 || button >= BTN_COUNT) return;
    if (pressed) gpio_clear(GPIOB, pins[button]);
    else gpio_set(GPIOB, pins[button]);
}

void sim_firmware_iteration(unsigned iteration) {
    delay_ms(5);
    switch (iteration) {
    case 20:
        sim_button_set(BTN_BACK, 1);
        break;
    case 60:
        sim_button_set(BTN_BACK, 0);
        break;
    case 80:
        sim_button_set(BTN_DOWN, 1);
        break;
    case 120:
        sim_button_set(BTN_DOWN, 0);
        break;
    case 140:
        sim_button_set(BTN_OK, 1);
        break;
    case 180:
        sim_button_set(BTN_OK, 0);
        break;
    case 200:
        sim_button_set(BTN_BACK, 1);
        break;
    case 240:
        sim_button_set(BTN_BACK, 0);
        break;
    default:
        break;
    }
    const char* name = 0;
    if (iteration == 10) name = "firmware_boot";
    else if (iteration == 100) name = "firmware_menu";
    else if (iteration == 160) name = "firmware_files";
    else if (iteration == 260) name = "firmware_final";
    if (name) {
        char path[512];
        snprintf(path, sizeof(path), "out/%s.ppm", name);
        sim_save_ppm(path);
    }
}

int sim_spi_byte_count(void) { return (int)g_panel.spi_bytes; }
int sim_reset_count(void) { return g_panel.reset_count; }
int sim_display_on(void) { return g_panel.display_on; }
int sim_backlight(void) { return g_panel.backlight; }
int sim_inverted(void) { return g_panel.inverted; }
uint8_t sim_madctl(void) { return g_panel.madctl; }
uint8_t sim_colmod(void) { return g_panel.colmod; }

uint16_t sim_pixel(int x, int y) {
    if (x < 0 || x >= LCD_W || y < 0 || y >= LCD_H) return 0;
    return g_panel.framebuffer[y * LCD_W + x];
}

static void panel_rgb888(int x, int y, uint8_t* rgb) {
    int on = g_panel.display_on && g_panel.backlight && g_panel.rst;
    uint16_t c = on ? g_panel.framebuffer[y * LCD_W + x] : 0;
    if (on && g_panel.inverted) c = (uint16_t)~c;
    unsigned r = (c >> 11) & 0x1F;
    unsigned g = (c >> 5) & 0x3F;
    unsigned b = c & 0x1F;
    if (g_panel.madctl & 0x08) {
        unsigned t = r;
        r = b;
        b = t;
    }
    rgb[0] = (uint8_t)((r << 3) | (r >> 2));
    rgb[1] = (uint8_t)((g << 2) | (g >> 4));
    rgb[2] = (uint8_t)((b << 3) | (b >> 2));
}

int sim_save_ppm(const char* path) {
    FILE* f = fopen(path, "wb");
    if (!f) return 0;
    fprintf(f, "P6\n%d %d\n255\n", LCD_W, LCD_H);
    uint8_t row[LCD_W * 3];
    for (int y = 0; y < LCD_H; y++) {
        for (int x = 0; x < LCD_W; x++) panel_rgb888(x, y, row + x * 3);
        if (fwrite(row, 1, sizeof(row), f) != sizeof(row)) {
            fclose(f);
            return 0;
        }
    }
    int ok = ferror(f) == 0;
    if (fclose(f) != 0) ok = 0;
    return ok;
}
