#include "../engine/app.h"
#include "../engine/gui.h"
#include "../engine/ui.h"
#include "../engine/icons.h"
#include "../src/system.h"

static void draw(void) {
    gui_clear();
    gui_round_rect(0, 16, GUI_W - 1, GUI_H - 13);
    int lw = gui_text_width("PURPLE") * 2;
    gui_text_scaled((GUI_W - lw) / 2, 26, "PURPLE", 2);
    gui_text(4, 52, "stm32f411ceu6 + st7735");
    gui_hline(8, GUI_W - 9, 66);

    gui_text(8, 74, "flash   512 KB");
    gui_text(8, 86, "sram    128 KB");
    gui_text(8, 98, "clock   48 MHz");
    gui_text(8, 110, "display 128x160");

    gui_draw_bitmap(8, 126, ICON_SIZE, ICON_SIZE, icon_info, 0);
    gui_text(30, 130, "v0.2 - vibe build");

    ui_hintbar("BACK:MENU");
}

static void on_enter(void) { draw(); }
static void on_event(const Event* ev) { (void)ev; }

const App app_about = { "ABOUT", on_enter, on_event, 0 };
