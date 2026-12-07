#include "../engine/app.h"
#include "../engine/gui.h"
#include "../src/system.h"

static void draw(void) {
    gui_clear();
    gui_text(20, 30, "PURPLE");
    gui_rect(18, 28, 66, 40);
    gui_text(8, 60, "STM32F411CEU6");
    gui_text(8, 74, "flipper-style multitool");
    gui_text(8, 100, "411 MHz? no.");
    gui_text(8, 112, "48 MHz of attitude");
}

static void on_enter(void) { draw(); }
static void on_event(const Event* ev) { (void)ev; }

const App app_about = { "ABOUT", on_enter, on_event, 0 };
