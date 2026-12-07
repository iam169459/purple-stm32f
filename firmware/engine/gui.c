#include "gui.h"
#include "../drivers/st7735.h"
#include "font.h"
#include <string.h>

static uint8_t g_fb[GUI_H * GUI_W / 8];
static int g_dirty;

void gui_set_dirty(void) { g_dirty = 1; }

void gui_clear(void) {
    memset(g_fb, 0, sizeof(g_fb));
    g_dirty = 1;
}

void gui_pixel(int x, int y, int on) {
    if (x < 0 || x >= GUI_W || y < 0 || y >= GUI_H) return;
    uint8_t* p = &g_fb[(uint32_t)y * (GUI_W / 8) + (x >> 3)];
    if (on) *p |= (uint8_t)(0x80 >> (x & 7));
    else *p &= (uint8_t)~(0x80 >> (x & 7));
    g_dirty = 1;
}

void gui_hline_c(int x0, int x1, int y, int on) {
    if (x0 > x1) { int t = x0; x0 = x1; x1 = t; }
    for (int x = x0; x <= x1; x++) gui_pixel(x, y, on);
}

void gui_hline(int x0, int x1, int y) { gui_hline_c(x0, x1, y, 1); }

void gui_vline_c(int x, int y0, int y1, int on) {
    if (y0 > y1) { int t = y0; y0 = y1; y1 = t; }
    for (int y = y0; y <= y1; y++) gui_pixel(x, y, on);
}

void gui_vline(int x, int y0, int y1) { gui_vline_c(x, y0, y1, 1); }

void gui_rect_c(int x0, int y0, int x1, int y1, int on) {
    gui_hline_c(x0, x1, y0, on);
    gui_hline_c(x0, x1, y1, on);
    gui_vline_c(x0, y0, y1, on);
    gui_vline_c(x1, y0, y1, on);
}

void gui_rect(int x0, int y0, int x1, int y1) { gui_rect_c(x0, y0, x1, y1, 1); }

void gui_line(int x0, int y0, int x1, int y1) {
    int dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int dy = y1 > y0 ? y1 - y0 : y0 - y1;
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = dx - dy;
    for (;;) {
        gui_pixel(x0, y0, 1);
        if (x0 == x1 && y0 == y1) break;
        int e2 = err * 2;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx) { err += dx; y0 += sy; }
    }
}

void gui_round_rect_c(int x0, int y0, int x1, int y1, int on) {
    gui_hline_c(x0 + 1, x1 - 1, y0, on);
    gui_hline_c(x0 + 1, x1 - 1, y1, on);
    gui_vline_c(x0, y0 + 1, y1 - 1, on);
    gui_vline_c(x1, y0 + 1, y1 - 1, on);
}

void gui_round_rect(int x0, int y0, int x1, int y1) { gui_round_rect_c(x0, y0, x1, y1, 1); }

void gui_fill_rect_c(int x0, int y0, int x1, int y1, int on) {
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++)
            gui_pixel(x, y, on);
}

void gui_fill_rect(int x0, int y0, int x1, int y1) { gui_fill_rect_c(x0, y0, x1, y1, 1); }

void gui_fill_round_rect_c(int x0, int y0, int x1, int y1, int on) {
    gui_fill_rect_c(x0 + 1, y0, x1 - 1, y1, on);
    gui_fill_rect_c(x0, y0 + 1, x1, y1 - 1, on);
}

void gui_fill_round_rect(int x0, int y0, int x1, int y1) { gui_fill_round_rect_c(x0, y0, x1, y1, 1); }

void gui_invert_rect(int x0, int y0, int x1, int y1) {
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            if (x < 0 || x >= GUI_W || y < 0 || y >= GUI_H) continue;
            uint8_t* p = &g_fb[(uint32_t)y * (GUI_W / 8) + (x >> 3)];
            *p ^= (uint8_t)(0x80 >> (x & 7));
        }
    g_dirty = 1;
}

void gui_draw_bitmap(int x, int y, int w, int h, const uint8_t* bmp, int invert) {
    for (int yy = 0; yy < h; yy++) {
        const uint8_t* col = bmp + (yy >> 3) * w;
        for (int xx = 0; xx < w; xx++) {
            int on = (col[xx] >> (yy & 7)) & 1;
            gui_pixel(x + xx, y + yy, on ^ (invert ? 1 : 0));
        }
    }
}

void gui_scrollbar(int x, int y, int h, int items, int visible, int offset) {
    if (items <= visible) return;
    gui_vline(x, y, y + h - 1);
    int thumb = (h * visible) / items;
    if (thumb < 6) thumb = 6;
    if (thumb > h) thumb = h;
    int range = h - thumb;
    int max_off = items - visible;
    int top = y + (max_off > 0 ? (range * offset) / max_off : 0);
    gui_fill_rect(x, top, x, top + thumb - 1);
}

void gui_text_c(int x, int y, const char* s, int on) {
    while (*s) {
        char c = *s++;
        if (c < 32 || c > 126) c = '?';
        const uint8_t* g = font6x8[c - 32];
        for (int cx = 0; cx < 6; cx++) {
            uint8_t bits = g[cx];
            for (int cy = 0; cy < 8; cy++) gui_pixel(x + cx, y + cy, ((bits >> cy) & 1) ? on : !on);
        }
        x += 6;
    }
}

void gui_text(int x, int y, const char* s) {
    gui_text_c(x, y, s, 1);
}

void gui_text_inv(int x, int y, const char* s) {
    int w = gui_text_width(s);
    gui_fill_rect(x, y, x + w - 1, y + 7);
    gui_text_c(x, y, s, 0);
}

void gui_text_scaled(int x, int y, const char* s, int scale) {
    while (*s) {
        char c = *s++;
        if (c < 32 || c > 126) c = '?';
        const uint8_t* g = font6x8[c - 32];
        for (int cx = 0; cx < 6; cx++) {
            uint8_t bits = g[cx];
            for (int cy = 0; cy < 8; cy++) {
                if ((bits >> cy) & 1) {
                    gui_fill_rect(x + cx * scale, y + cy * scale,
                                  x + cx * scale + scale - 1, y + cy * scale + scale - 1);
                }
            }
        }
        x += 6 * scale;
    }
}

int gui_text_width(const char* s) { return (int)strlen(s) * 6; }

void gui_flush(void) {
    lcd_blit_1bpp(g_fb, 0xFFFF, 0x0000);
    g_dirty = 0;
}

void gui_offscreen_begin(void) { g_dirty = 0; }
void gui_offscreen_end(void) { g_dirty = 1; }
