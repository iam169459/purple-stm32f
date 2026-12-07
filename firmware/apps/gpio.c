#include "../engine/app.h"
#include "../engine/gui.h"
#include "../engine/ui.h"
#include "../include/stm32f411.h"

#define DIO_COUNT 4

typedef struct {
    GPIO_TypeDef* port;
    unsigned pin;
    const char* label;
} Dio;

static const Dio g_dio[DIO_COUNT] = {
    { GPIOA, 1, "PA1" },
    { GPIOB, 4, "PB4" },
    { GPIOB, 5, "PB5" },
    { GPIOC, 14, "PC14" },
};

static int g_sel;

static void apply(int i) {
    gpio_mode(g_dio[i].port, g_dio[i].pin, GPIO_MODE_OUTPUT, GPIO_OTYPE_PP,
              GPIO_OSPEED_LOW, GPIO_PULL_NONE);
}

static void draw(void) {
    gui_clear();
    gui_text(4, 18, "DIGITAL IO");
    for (int i = 0; i < DIO_COUNT; i++) {
        int y = 40 + i * 14;
        char line[24];
        unsigned o = 0;
        const char* l = g_dio[i].label;
        while (*l && o < 22) line[o++] = *l++;
        line[o++] = ':';
        line[o++] = ' ';
        line[o++] = gpio_read(g_dio[i].port, g_dio[i].pin) ? '1' : '0';
        line[o] = 0;
        if (i == g_sel) {
            gui_fill_round_rect(4, y - 3, GUI_W - 8, y + 10);
            gui_text_c(8, y, line, 0);
        } else {
            gui_text(8, y, line);
        }
    }
    ui_hintbar("OK:TOGGLE");
}

static void on_enter(void) {
    g_sel = 0;
    for (int i = 0; i < DIO_COUNT; i++) apply(i);
    draw();
}

static void on_event(const Event* ev) {
    if (ev->type != EV_PRESS && ev->type != EV_REPEAT) return;
    switch (ev->button) {
    case BTN_UP:
        if (g_sel > 0) { g_sel--; draw(); }
        break;
    case BTN_DOWN:
        if (g_sel < DIO_COUNT - 1) { g_sel++; draw(); }
        break;
    case BTN_OK:
        gpio_toggle(g_dio[g_sel].port, g_dio[g_sel].pin);
        draw();
        break;
    default:
        break;
    }
}

const App app_gpio = { "GPIO", on_enter, on_event, 0 };
