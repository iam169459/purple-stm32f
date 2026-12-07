#include "ui.h"
#include "gui.h"
#include "../src/system.h"
#include <string.h>

#define BAR_H 13

static void draw_clock(int x_right, int y) {
    uint32_t s = millis() / 1000u;
    uint32_t m = s / 60u;
    if (m > 99u) m = 99u;
    char buf[6];
    buf[0] = (char)('0' + (m / 10u) % 10u);
    buf[1] = (char)('0' + m % 10u);
    buf[2] = ':';
    buf[3] = (char)('0' + (s / 10u) % 6u);
    buf[4] = (char)('0' + s % 10u);
    buf[5] = 0;
    gui_text_c(x_right - gui_text_width(buf), y, buf, 0);
}

static void draw_battery(int x, int y, int pct) {
    gui_rect_c(x, y, x + 14, y + 7, 0);
    gui_fill_rect_c(x + 15, y + 2, x + 16, y + 4, 0);
    int segs = (pct + 24) / 25;
    if (segs > 4) segs = 4;
    for (int i = 0; i < segs; i++) {
        gui_fill_rect_c(x + 2 + i * 3, y + 2, x + 4 + i * 3, y + 5, 0);
    }
}

static void draw_sd(int x, int y, int mounted) {
    gui_round_rect_c(x, y, x + 8, y + 9, 0);
    gui_hline_c(x + 5, x + 7, y + 1, 0);
    gui_vline_c(x + 5, y + 1, y + 3, 0);
    if (mounted) gui_fill_rect_c(x + 2, y + 3, x + 6, y + 7, 0);
}

void ui_statusbar(const char* title, const UiStatus* st) {
    gui_fill_rect(0, 0, GUI_W - 1, BAR_H - 1);
    gui_text_c(3, 3, title ? title : "", 0);
    draw_clock(GUI_W - 44, 3);
    gui_vline_c(GUI_W - 42, 1, BAR_H - 2, 0);
    draw_battery(GUI_W - 20, 3, st ? st->battery_pct : 0);
    draw_sd(GUI_W - 37, 2, st ? st->sd_mounted : 0);
    gui_hline(0, GUI_W - 1, BAR_H);
}

void ui_hintbar(const char* hints) {
    gui_fill_rect(0, GUI_H - 11, GUI_W - 1, GUI_H - 1);
    gui_text_c(3, GUI_H - 9, hints ? hints : "", 0);
}
