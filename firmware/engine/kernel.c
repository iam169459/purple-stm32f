#include "kernel.h"
#include "gui.h"
#include "ui.h"
#include "storage.h"
#include "../drivers/input.h"
#include "../drivers/led.h"
#include "../src/system.h"
#include <string.h>

#ifdef SIMULATION
#include "../fullsim/sim_firmware.h"
#ifndef SIM_KERNEL_ITERATIONS
#define SIM_KERNEL_ITERATIONS 300
#endif
#endif

#define MAX_DEPTH 3

static const App* g_stack[MAX_DEPTH];
static int g_depth;
static const char* g_title;

void kernel_start(const App* app) {
    if (g_depth >= MAX_DEPTH) return;
    g_stack[g_depth++] = app;
    g_title = app->name;
    if (app->on_enter) app->on_enter();
}

void kernel_stop(void) {
    if (g_depth <= 1) return;
    const App* app = g_stack[--g_depth];
    if (app->on_exit) app->on_exit();
    gui_clear();
    const App* parent = g_stack[g_depth - 1];
    g_title = parent->name;
    if (parent->on_enter) parent->on_enter();
}

int kernel_depth(void) { return g_depth; }

void kernel_draw_statusbar(const char* title) {
    UiStatus st;
    st.battery_pct = 80;
    st.sd_mounted = storage_ready();
    ui_statusbar(title, &st);
}

void kernel_run(void) {
    Event ev;
    gui_offscreen_begin();
    if (g_depth > 0) {
        kernel_draw_statusbar(g_title);
    }
    gui_flush();

    unsigned tick_count = 0;
    uint32_t last_tick = millis();
#ifdef SIMULATION
    for (unsigned sim_iter = 0; sim_iter < SIM_KERNEL_ITERATIONS; sim_iter++) {
        sim_firmware_iteration(sim_iter);
#else
    for (;;) {
#endif
        input_scan();
        int had = 0;
        while (input_pop(&ev)) {
            had = 1;
            if (ev.type == EV_PRESS && ev.button == BTN_BACK && g_depth > 1) {
                kernel_stop();
                continue;
            }
            if (g_depth > 0 && g_stack[g_depth - 1]->on_event) {
                g_stack[g_depth - 1]->on_event(&ev);
            }
        }
        uint32_t now = millis();
        if (now - last_tick >= 33) {
            last_tick = now;
            tick_count++;
            if ((tick_count & 7u) == 0) led_toggle();
            if (g_depth > 0 && g_stack[g_depth - 1]->on_event) {
                Event tick = { EV_TICK, BTN_COUNT };
                g_stack[g_depth - 1]->on_event(&tick);
            }
            had = 1;
        }
        if (had) {
            kernel_draw_statusbar(g_title);
            gui_flush();
        }
        for (volatile uint32_t n = 2000; n; n--) {}
    }
}
