#include "selftest.h"
#include "../engine/app.h"
#include "../engine/gui.h"
#include "../engine/ui.h"
#include "../engine/kernel.h"
#include "../engine/storage.h"
#include "../drivers/input.h"
#include "../src/system.h"
#include <string.h>

typedef enum {
    ST_RAM = 0,
    ST_DISPLAY,
    ST_SD,
    ST_BUTTONS,
    ST_DONE,
    ST_COUNT
} Step;

static Step g_step;
static int g_ram_ok;
static uint32_t g_ram_ms;
static int g_sd_ok;
static int g_sd_files;
static uint8_t g_btn_seen[BTN_COUNT];

static int ram_test(void) {
    static uint8_t buf[4096];
    static const uint8_t patterns[] = { 0x00, 0xFF, 0xAA, 0x55, 0xC3 };
    uint32_t t0 = millis();
    for (unsigned p = 0; p < sizeof(patterns); p++) {
        memset(buf, patterns[p], sizeof(buf));
        for (unsigned i = 0; i < sizeof(buf); i++) {
            if (buf[i] != patterns[p]) return 0;
        }
    }
    for (unsigned i = 0; i < sizeof(buf); i++) buf[i] = (uint8_t)(i ^ 0xA5);
    for (unsigned i = 0; i < sizeof(buf); i++) {
        if (buf[i] != (uint8_t)(i ^ 0xA5)) return 0;
    }
    g_ram_ms = millis() - t0;
    return 1;
}

static void draw_header(const char* title) {
    gui_clear();
    gui_text(4, 20, title);
    gui_hline(4, GUI_W - 5, 30);
}

static void draw(void) {
    switch (g_step) {
    case ST_RAM:
        draw_header("RAM TEST");
        gui_text(4, 40, g_ram_ok ? "4 KB PATTERN PASS" : "4 KB PATTERN FAIL");
        gui_text(4, 54, g_ram_ok ? "ok" : "sram fault");
        {
            char line[24];
            unsigned v = g_ram_ms, o = 0;
            const char* p = "time: ";
            while (*p) line[o++] = *p++;
            if (v == 0) line[o++] = '0';
            char digits[6];
            unsigned d = 0;
            while (v) { digits[d++] = (char)('0' + v % 10); v /= 10; }
            while (d) line[o++] = digits[--d];
            line[o] = 0;
            gui_text(4, 68, line);
        }
        ui_hintbar("OK:NEXT");
        break;
    case ST_DISPLAY:
        draw_header("DISPLAY TEST");
        for (int y = 34; y < 146; y += 8) {
            for (int x = 4; x < GUI_W - 4; x += 8) {
                int on = ((x >> 3) + (y >> 3)) & 1;
                if (on) gui_fill_rect(x, y, x + 7, y + 7);
            }
        }
        gui_round_rect(2, 32, GUI_W - 3, 148);
        ui_hintbar("OK:NEXT  CHECKERBOARD OK?");
        break;
    case ST_SD:
        draw_header("SD CARD");
        if (g_sd_ok) {
            gui_text(4, 40, "MOUNT OK");
            gui_text(4, 54, g_sd_files ? "root entries:" : "card empty");
            if (g_sd_files) {
                char line[20];
                unsigned v = (unsigned)g_sd_files, o = 0, d = 0;
                char digits[8];
                while (v) { digits[d++] = (char)('0' + v % 10); v /= 10; }
                if (!d) line[o++] = '0';
                while (d) line[o++] = digits[--d];
                line[o] = 0;
                gui_text(4, 68, line);
            }
        } else {
            gui_text(4, 40, "MOUNT FAILED");
            gui_text(4, 54, "no card / no fat");
        }
        ui_hintbar("OK:NEXT");
        break;
    case ST_BUTTONS:
        draw_header("BUTTONS");
        for (unsigned b = 0; b < BTN_COUNT; b++) {
            static const char* names[BTN_COUNT] = { "UP", "DOWN", "OK", "BACK" };
            int x = 8 + (int)b * 30;
            if (g_btn_seen[b]) {
                gui_fill_round_rect(x, 44, x + 24, 68);
                gui_text_c(x + 3, 52, names[b], 0);
            } else {
                gui_round_rect(x, 44, x + 24, 68);
                gui_text(x + 3, 52, names[b]);
            }
        }
        gui_text(4, 84, g_btn_seen[0] && g_btn_seen[1] && g_btn_seen[2] && g_btn_seen[3]
                     ? "ALL BUTTONS OK" : "PRESS EACH BUTTON");
        ui_hintbar("PRESS ALL 4");
        break;
    default:
        draw_header("SELF TEST");
        gui_text(4, 40, "COMPLETE");
        ui_hintbar("BACK:EXIT");
        break;
    }
}

static void run_step(void) {
    switch (g_step) {
    case ST_RAM:
        g_ram_ok = ram_test();
        break;
    case ST_DISPLAY:
        break;
    case ST_SD:
        g_sd_ok = storage_mount();
        g_sd_files = 0;
        if (g_sd_ok) {
            FatEntry entries[FAT_MAX_FILES];
            storage_list(entries, &g_sd_files);
        }
        break;
    default:
        break;
    }
}

static void on_enter(void) {
    g_step = ST_RAM;
    memset(g_btn_seen, 0, sizeof(g_btn_seen));
    run_step();
    draw();
}

static void on_event(const Event* ev) {
    if (ev->type == EV_PRESS) {
        for (unsigned b = 0; b < BTN_COUNT; b++) {
            if (ev->button == (Button)b) g_btn_seen[b] = 1;
        }
    }
    if (ev->type != EV_PRESS && ev->type != EV_REPEAT) return;
    if (ev->button == BTN_OK || (ev->button == BTN_DOWN && g_step != ST_BUTTONS)) {
        if (g_step < ST_DONE) {
            g_step = (Step)(g_step + 1);
            run_step();
            draw();
        }
    } else {
        draw();
    }
}

const App app_selftest = { "TEST", on_enter, on_event, 0 };
