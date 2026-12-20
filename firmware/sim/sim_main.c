#include <stdio.h>
#include <string.h>
#include "sim_hw.h"
#include "engine/app.h"
#include "engine/gui.h"
#include "engine/ui.h"
#include "engine/kernel.h"
#include "engine/icons.h"
#include "engine/storage.h"
#include "drivers/spi.h"
#include "drivers/st7735.h"
#include "src/system.h"
#include "apps/menu.h"
#include "apps/about.h"
#include "apps/selftest.h"
#include "apps/dino.h"
#include "apps/snake.h"
#include "apps/pong.h"

static const App fake_files = { "FILES", 0, 0, 0 };
static const App fake_gpio = { "GPIO", 0, 0, 0 };

const App* const* app_registry(int* count) {
    static const App* list[8] = {
        &app_menu, &fake_files, &fake_gpio, &app_dino,
        &app_snake, &app_pong, &app_about, &app_selftest,
    };
    *count = 8;
    return list;
}

void kernel_start(const App* app) {
    if (app && app->on_enter) app->on_enter();
}

int storage_mount(void) { return 0; }

FatStatus storage_list(FatEntry* out, int* count) {
    (void)out;
    *count = 0;
    return FAT_OK;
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

static int save_panel(const char* out_dir, const char* name) {
    char path[512];
    int n = snprintf(path, sizeof(path), "%s/%s.ppm", out_dir, name);
    if (n < 0 || (size_t)n >= sizeof(path)) return 0;
    if (!sim_save_ppm(path)) {
        fprintf(stderr, "cannot write %s\n", path);
        return 0;
    }
    return 1;
}

static int save_frame(const char* out_dir, const char* name, const char* title) {
    UiStatus st = { 80, 1 };
    ui_statusbar(title, &st);
    gui_flush();
    return save_panel(out_dir, name);
}

static int render_demo(const char* out_dir) {
    sim_reset();
    spi1_init();
    lcd_init();
    lcd_backlight(1);

    menu_on_enter();
    if (!save_frame(out_dir, "menu", "MAIN")) return 1;

    about_on_enter();
    if (!save_frame(out_dir, "about", "ABOUT")) return 1;

    selftest_on_enter();
    if (!save_frame(out_dir, "selftest_ram", "TEST")) return 1;
    Event ev = { EV_PRESS, BTN_OK };
    selftest_on_event(&ev);
    if (!save_frame(out_dir, "selftest_display", "TEST")) return 1;

    dino_on_enter();
    if (!save_frame(out_dir, "dino", "DINO")) return 1;
    Event tick = { EV_TICK, BTN_COUNT };
    dino_on_event(&tick);
    if (!save_frame(out_dir, "dino_tick", "DINO")) return 1;

    snake_on_enter();
    if (!save_frame(out_dir, "snake", "SNAKE")) return 1;

    pong_on_enter();
    if (!save_frame(out_dir, "pong", "PONG")) return 1;

    splash_run();
    if (!save_panel(out_dir, "splash")) return 1;

    printf("simulator frames written to %s\n", out_dir);
    return 0;
}

static int g_failures;

#define CHECK(c) do { \
    if (!(c)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); \
        g_failures++; \
    } \
} while (0)

static void test_init(void) {
    sim_reset();
    spi1_init();
    lcd_init();
    CHECK(sim_spi_byte_count() > 0);
    CHECK(sim_reset_count() >= 1);
    CHECK(sim_display_on());
    CHECK(sim_backlight());
    CHECK(sim_madctl() == 0);
    CHECK(sim_colmod() == 5);
    CHECK(!sim_inverted());
}

static void test_pixels(void) {
    sim_reset();
    spi1_init();
    lcd_init();
    lcd_backlight(1);
    gui_clear();
    gui_pixel(0, 0, 1);
    gui_pixel(64, 80, 1);
    gui_pixel(127, 159, 1);
    gui_flush();
    CHECK(sim_pixel(0, 0) == 0xFFFF);
    CHECK(sim_pixel(64, 80) == 0xFFFF);
    CHECK(sim_pixel(127, 159) == 0xFFFF);
    CHECK(sim_pixel(1, 0) == 0x0000);
    CHECK(sim_pixel(127, 158) == 0x0000);
}

static void test_rgb565(void) {
    sim_reset();
    spi1_init();
    lcd_init();
    lcd_backlight(1);
    uint16_t pix[4] = { 0xF800, 0x07E0, 0x001F, 0xFFFF };
    lcd_set_window(0, 0, 1, 1);
    lcd_blit_rgb565(pix, 4);
    CHECK(sim_pixel(0, 0) == 0xF800);
    CHECK(sim_pixel(1, 0) == 0x07E0);
    CHECK(sim_pixel(0, 1) == 0x001F);
    CHECK(sim_pixel(1, 1) == 0xFFFF);
}

static void test_backlight(void) {
    lcd_backlight(0);
    CHECK(!sim_backlight());
    lcd_backlight(1);
    CHECK(sim_backlight());
}

static int run_tests(void) {
    g_failures = 0;
    test_init();
    test_pixels();
    test_rgb565();
    test_backlight();
    if (g_failures) {
        fprintf(stderr, "%d simulator checks failed\n", g_failures);
        return 1;
    }
    printf("simulator tests passed\n");
    return 0;
}

int main(int argc, char** argv) {
    if (argc > 1 && strcmp(argv[1], "test") == 0) return run_tests();
    if (argc > 1 && strcmp(argv[1], "demo") != 0) {
        fprintf(stderr, "usage: %s [test|demo [out-dir]]\n", argv[0]);
        return 2;
    }
    const char* out_dir = argc > 2 ? argv[2] : "out";
    return render_demo(out_dir);
}
