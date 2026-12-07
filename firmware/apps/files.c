#include "files.h"
#include "../engine/app.h"
#include "../engine/gui.h"
#include "../engine/ui.h"
#include "../engine/kernel.h"
#include "../engine/storage.h"
#include "../engine/pluginvm.h"
#include "../drivers/st7735.h"
#include "../drivers/input.h"
#include "../include/stm32f411.h"
#include "../src/system.h"
#include <string.h>

#define SCRIPT_CAP 4096

static FatEntry g_entries[FAT_MAX_FILES];
static int g_count;
static int g_sel;
static int g_scroll;

static const char* ext_of(const char* name) {
    const char* dot = 0;
    for (const char* p = name; *p; p++) if (*p == '.') dot = p;
    return dot ? dot + 1 : "";
}

static void draw(void) {
    gui_clear();
    if (!storage_ready()) {
        gui_text(4, 20, "NO SD CARD");
        return;
    }
    if (g_count == 0) {
        gui_text(4, 20, "SD EMPTY");
        return;
    }
    if (g_sel < g_scroll) g_scroll = g_sel;
    if (g_sel >= g_scroll + 9) g_scroll = g_sel - 8;
    for (int i = g_scroll; i < g_count && i < g_scroll + 9; i++) {
        int y = 16 + (i - g_scroll) * 15;
        char line[24];
        unsigned o = 0;
        if (g_entries[i].attr & 0x10) line[o++] = '[';
        const char* n = g_entries[i].name;
        while (*n && o < 22) line[o++] = *n++;
        if (g_entries[i].attr & 0x10 && o < 23) line[o++] = ']';
        line[o] = 0;
        if (i == g_sel) {
            gui_fill_round_rect(1, y - 2, GUI_W - 8, y + 11);
            gui_text_c(4, y, line, 0);
        } else {
            gui_text(4, y, line);
        }
    }
    gui_scrollbar(GUI_W - 3, 14, 9 * 15, g_count, 9, g_scroll);
    ui_hintbar("OK:OPEN");
}

static void vm_text(int x, int y, const char* s) { gui_text(x, y, s); }
static void vm_pixel(int x, int y) { gui_pixel(x, y, 1); }
static void vm_rect(int x0, int y0, int x1, int y1) { gui_rect(x0, y0, x1, y1); }
static void vm_line(int x0, int y0, int x1, int y1) { gui_line(x0, y0, x1, y1); }
static void vm_flush(void) { gui_flush(); }
static void vm_delay(int ms) { delay_ms((uint32_t)ms); }
static void vm_backlight(int on) { lcd_backlight(on); }
static void vm_gpio_write(int port, int pin, int val) {
    static const GPIO_TypeDef* ports[3] = { GPIOA, GPIOB, GPIOC };
    gpio_mode((GPIO_TypeDef*)ports[port], (unsigned)pin, GPIO_MODE_OUTPUT, GPIO_OTYPE_PP,
              GPIO_OSPEED_LOW, GPIO_PULL_NONE);
    gpio_write((GPIO_TypeDef*)ports[port], (unsigned)pin, val);
}
static int vm_gpio_read(int port, int pin) {
    static const GPIO_TypeDef* ports[3] = { GPIOA, GPIOB, GPIOC };
    gpio_mode((GPIO_TypeDef*)ports[port], (unsigned)pin, GPIO_MODE_INPUT, GPIO_OTYPE_PP,
              GPIO_OSPEED_LOW, GPIO_PULL_UP);
    return gpio_read((GPIO_TypeDef*)ports[port], (unsigned)pin);
}
static int vm_aborted(void) {
    input_scan();
    Event ev;
    while (input_pop(&ev)) {
        if (ev.type == EV_PRESS && ev.button == BTN_BACK) return 1;
    }
    return 0;
}

static void run_plugin(const char* name) {
    static char script[SCRIPT_CAP];
    int len = storage_read_all(name, (uint8_t*)script, SCRIPT_CAP - 1);
    gui_clear();
    if (len < 0) {
        gui_text(4, 20, "READ FAILED");
        delay_ms(800);
        return;
    }
    gui_offscreen_begin();
    static const PluginVmHooks hooks = {
        gui_clear, vm_text, vm_pixel, vm_rect, vm_line, vm_flush, vm_delay,
        vm_backlight, vm_gpio_write, vm_gpio_read, 0, vm_aborted,
    };
    char err[PLUGINVM_ERR_CAP];
    int rc = pluginvm_exec(script, &hooks, err, sizeof(err));
    lcd_backlight(1);
    gui_clear();
    if (rc == -2) {
        gui_text(4, 20, "SCRIPT ABORTED");
    } else if (rc < 0) {
        gui_text(4, 20, "SCRIPT ERROR:");
        gui_text(4, 34, err);
    } else {
        gui_text(4, 20, "SCRIPT DONE");
    }
    gui_flush();
    while (!vm_aborted()) delay_ms(10);
}

static void view_text(const char* name) {
    static char buf[2048];
    int len = storage_read_all(name, (uint8_t*)buf, sizeof(buf) - 1);
    gui_clear();
    if (len < 0) {
        gui_text(4, 20, "READ FAILED");
        gui_flush();
        delay_ms(800);
        return;
    }
    int top = 0;
    for (;;) {
        gui_clear();
        gui_fill_rect(0, 0, GUI_W - 1, 10);
        gui_text_inv(2, 2, name);
        int row = 0;
        int shown = 0;
        int i = 0;
        while (buf[i] && row <= top + 12) {
            static char line[22];
            unsigned o = 0;
            while (buf[i] && buf[i] != '\n' && o < 21) line[o++] = buf[i++];
            line[o] = 0;
            if (buf[i] == '\n') i++;
            if (row >= top && row < top + 12) {
                gui_text(2, 14 + (row - top) * 10, line);
                shown = 1;
            }
            row++;
        }
        if (!shown) gui_text(4, 20, "(end)");
        gui_flush();
        Event ev;
        do {
            delay_ms(10);
            input_scan();
            int got = 0;
            while (input_pop(&ev)) got = 1;
            if (vm_aborted()) { ev.button = BTN_BACK; ev.type = EV_PRESS; got = 1; }
            if (got) break;
        } while (1);
        if (ev.type == EV_PRESS && ev.button == BTN_BACK) break;
        if (ev.button == BTN_UP && top > 0) top--;
        if (ev.button == BTN_DOWN && shown) top++;
    }
    draw();
}

static void open_entry(int idx) {
    FatEntry* e = &g_entries[idx];
    if (e->attr & 0x10) return;
    const char* ext = ext_of(e->name);
    if (!strcmp(ext, "DFP") || !strcmp(ext, "dfp")) {
        run_plugin(e->name);
        draw();
    } else if (!strcmp(ext, "TXT") || !strcmp(ext, "txt")) {
        view_text(e->name);
        draw();
    } else {
        gui_clear();
        gui_text(4, 40, "UNKNOWN TYPE");
        gui_flush();
        delay_ms(600);
        draw();
    }
}

static void on_enter(void) {
    g_sel = 0;
    g_scroll = 0;
    g_count = 0;
    if (storage_ready()) {
        storage_list(g_entries, &g_count);
    }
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
        if (g_count > 0) open_entry(g_sel);
        break;
    default:
        break;
    }
}

const App app_files = { "FILES", on_enter, on_event, 0 };
