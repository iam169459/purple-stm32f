#include "../engine/app.h"
#include "../engine/kernel.h"
#include "../engine/gui.h"
#include "../engine/ui.h"
#include "../engine/icons.h"
#include "menu.h"
#include <string.h>

#define ROW_H 20
#define ROWS_VISIBLE 6

static int g_sel;
static int g_count;
static const App* const* g_list;

static const uint8_t* icon_of(int i) {
    const char* n = g_list[i]->name;
    if (!strcmp(n, "FILES")) return icon_folder;
    if (!strcmp(n, "ABOUT")) return icon_info;
    if (!strcmp(n, "SNAKE")) return icon_snake;
    if (!strcmp(n, "DINO") || !strcmp(n, "PONG")) return icon_game;
    return icon_chip;
}

static void draw(void) {
    gui_clear();
    int scroll = g_sel - ROWS_VISIBLE + 1;
    if (scroll < 0) scroll = 0;
    int first = scroll;
    for (int row = 0; row < ROWS_VISIBLE; row++) {
        int i = first + row;
        if (i >= g_count) break;
        int y = 16 + row * ROW_H;
        int selected = (i == g_sel);
        if (selected) {
            gui_fill_round_rect(2, y, GUI_W - 7, y + ROW_H - 2);
            gui_text_c(28, y + 6, g_list[i]->name, 0);
            gui_draw_bitmap(8, y + 2, ICON_SIZE, ICON_SIZE, icon_of(i), 1);
        } else {
            gui_text(28, y + 6, g_list[i]->name);
            gui_draw_bitmap(8, y + 2, ICON_SIZE, ICON_SIZE, icon_of(i), 0);
        }
    }
    gui_scrollbar(GUI_W - 3, 16, ROWS_VISIBLE * ROW_H, g_count, ROWS_VISIBLE, first);
    ui_hintbar("OK:OPEN");
}

static void on_enter(void) {
    g_list = app_registry(&g_count);
    g_sel = 0;
    draw();
}

static void on_event(const Event* ev) {
    if (ev->type != EV_PRESS && ev->type != EV_REPEAT) return;
    switch (ev->button) {
    case BTN_UP:
        if (g_sel > 0) { g_sel--; draw(); }
        break;
    case BTN_DOWN:
        if (g_sel < g_count - 1) { g_sel++; draw(); }
        break;
    case BTN_OK:
        if (g_list[g_sel] != &app_menu) kernel_start(g_list[g_sel]);
        break;
    default:
        break;
    }
}

const App app_menu = { "MAIN", on_enter, on_event, 0 };
