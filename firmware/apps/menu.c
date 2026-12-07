#include "../engine/app.h"
#include "../engine/kernel.h"
#include "../engine/gui.h"
#include "menu.h"

static int g_sel;
static int g_count;
static const App* const* g_list;

static void draw(void) {
    gui_clear();
    for (int i = 0; i < g_count; i++) {
        int y = 20 + i * 14;
        if (i == g_sel) gui_text_inv(4, y, g_list[i]->name);
        else gui_text(4, y, g_list[i]->name);
    }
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
