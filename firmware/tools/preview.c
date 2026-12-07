#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "engine/gui.h"
#include "engine/ui.h"
#include "engine/app.h"
#include "engine/kernel.h"
#include "engine/icons.h"

static uint8_t g_capture[160 * 128 / 8];
static int g_frames;

void lcd_blit_1bpp(const uint8_t* fb, uint16_t fg, uint16_t bg) {
    (void)fg; (void)bg;
    memcpy(g_capture, fb, sizeof(g_capture));
    g_frames++;
    char path[64];
    snprintf(path, sizeof(path), "frame_%d.pbm", g_frames);
    FILE* f = fopen(path, "wb");
    if (f) {
        fprintf(f, "P4\n128 160\n");
        fwrite(g_capture, 1, sizeof(g_capture), f);
        fclose(f);
    }
}

void delay_ms(uint32_t ms) { (void)ms; }
uint32_t millis(void) { return 1234; }
void kernel_start(const App* app) { (void)app; }

#include "../engine/storage.h"
int storage_mount(void) { return 0; }
FatStatus storage_list(FatEntry* out, int* count) { (void)out; *count = 0; return FAT_OK; }

static const App fake_apps[8] = {
    { "MAIN", 0, 0, 0 },
    { "FILES", 0, 0, 0 },
    { "GPIO", 0, 0, 0 },
    { "DINO", 0, 0, 0 },
    { "SNAKE", 0, 0, 0 },
    { "PONG", 0, 0, 0 },
    { "ABOUT", 0, 0, 0 },
    { "TEST", 0, 0, 0 },
};

const App* const* app_registry(int* count) {
    static const App* list[8] = {
        &fake_apps[0], &fake_apps[1], &fake_apps[2], &fake_apps[3],
        &fake_apps[4], &fake_apps[5], &fake_apps[6], &fake_apps[7],
    };
    *count = 8;
    return list;
}

#define draw menu_draw
#define on_enter menu_on_enter
#define on_event menu_on_event
#include "../apps/menu.c"
#undef draw
#undef on_enter
#undef on_event

#define draw about_draw
#define on_enter about_on_enter
#define on_event about_on_event
#include "../apps/about.c"
#undef draw
#undef on_enter
#undef on_event

#define draw selftest_draw
#define on_enter selftest_on_enter
#define on_event selftest_on_event
#include "../apps/selftest.c"
#undef draw
#undef on_enter
#undef on_event

#define draw dino_draw
#define on_enter dino_on_enter
#define on_event dino_on_event
#include "../apps/dino.c"
#undef draw
#undef on_enter
#undef on_event

#define draw snake_draw
#define on_enter snake_on_enter
#define on_event snake_on_event
#include "../apps/snake.c"
#undef draw
#undef on_enter
#undef on_event

#define draw pong_draw
#define on_enter pong_on_enter
#define on_event pong_on_event
#include "../apps/pong.c"
#undef draw
#undef on_enter
#undef on_event

#include "../src/splash.c"

static void save(const char* name) {
    char path[64];
    snprintf(path, sizeof(path), "%s.pbm", name);
    FILE* f = fopen(path, "wb");
    if (f) {
        fprintf(f, "P4\n128 160\n");
        fwrite(g_capture, 1, sizeof(g_capture), f);
        fclose(f);
    }
}

int main(void) {
    UiStatus st = { 80, 1 };

    g_list = app_registry(&g_count);
    g_sel = 1;
    menu_draw();
    ui_statusbar("MAIN", &st);
    gui_flush();
    save("menu");

    about_draw();
    ui_statusbar("ABOUT", &st);
    gui_flush();
    save("about");

    selftest_on_enter();
    ui_statusbar("TEST", &st);
    gui_flush();
    save("selftest_ram");

    Event ev = { EV_PRESS, BTN_OK };
    selftest_on_event(&ev);
    ui_statusbar("TEST", &st);
    gui_flush();
    save("selftest_display");

    selftest_on_event(&ev);
    selftest_on_event(&ev);
    ui_statusbar("TEST", &st);
    gui_flush();
    save("selftest_buttons");

    dino_on_enter();
    ui_statusbar("DINO", &st);
    gui_flush();
    save("dino");

    snake_on_enter();
    ui_statusbar("SNAKE", &st);
    gui_flush();
    save("snake");

    pong_on_enter();
    ui_statusbar("PONG", &st);
    gui_flush();
    save("pong");

    splash_run();
    save("splash");
    printf("preview frames written\n");
    return 0;
}
