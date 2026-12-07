#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../engine/pluginvm.h"

static char g_log[4096];
static size_t g_log_len;
static int g_delay_total;
static int g_abort_after;
static int g_ticks;
static int g_gpio_writes;

static void log_op(const char* fmt, const char* s) {
    if (g_log_len >= sizeof(g_log) - 16) return;
    g_log_len += (size_t)snprintf(g_log + g_log_len, sizeof(g_log) - g_log_len, fmt, s);
}

static void h_clear(void) { log_op("clear;", 0); }
static void h_text(int x, int y, const char* s) {
    if (g_log_len >= sizeof(g_log) - 16) return;
    g_log_len += (size_t)snprintf(g_log + g_log_len, sizeof(g_log) - g_log_len,
                                  "text %d %d '%s';", x, y, s);
}
static void h_pixel(int x, int y) {
    if (g_log_len >= sizeof(g_log) - 16) return;
    g_log_len += (size_t)snprintf(g_log + g_log_len, sizeof(g_log) - g_log_len, "px %d %d;", x, y);
}
static void h_rect(int x0, int y0, int x1, int y1) {
    if (g_log_len >= sizeof(g_log) - 16) return;
    g_log_len += (size_t)snprintf(g_log + g_log_len, sizeof(g_log) - g_log_len,
                                  "rect %d %d %d %d;", x0, y0, x1, y1);
}
static void h_line(int x0, int y0, int x1, int y1) {
    if (g_log_len >= sizeof(g_log) - 16) return;
    g_log_len += (size_t)snprintf(g_log + g_log_len, sizeof(g_log) - g_log_len,
                                  "line %d %d %d %d;", x0, y0, x1, y1);
}
static void h_flush(void) { log_op("flush;", 0); }
static void h_delay(int ms) {
    g_delay_total += ms;
    g_ticks += ms;
}
static void h_backlight(int on) { log_op(on ? "bl1;" : "bl0;", 0); }
static void h_gpio_write(int port, int pin, int val) {
    g_gpio_writes++;
    if (g_log_len >= sizeof(g_log) - 16) return;
    g_log_len += (size_t)snprintf(g_log + g_log_len, sizeof(g_log) - g_log_len,
                                  "gpio %c%d=%d;", 'A' + port, pin, val);
}
static int h_gpio_read(int port, int pin) { return port == 0 && pin == 0; }
static int h_aborted(void) { return g_abort_after > 0 && g_ticks >= g_abort_after; }

static const PluginVmHooks g_hooks = {
    h_clear, h_text, h_pixel, h_rect, h_line, h_flush,
    h_delay, h_backlight, h_gpio_write, h_gpio_read, 0, h_aborted,
};

static int run(char* script, char* err) {
    g_delay_total = 0;
    g_ticks = 0;
    g_gpio_writes = 0;
    g_log_len = 0;
    g_log[0] = 0;
    return pluginvm_exec(script, &g_hooks, err, PLUGINVM_ERR_CAP);
}

static void test_sequential(void) {
    char err[PLUGINVM_ERR_CAP];
    char script[] = "clear\ntext 0 0 \"hi\"\nflush\nend";
    assert(run(script, err) == 0);
    assert(strcmp(g_log, "clear;text 0 0 'hi';flush;") == 0);
    printf("ok: sequential\n");
}

static void test_comments_and_blanks(void) {
    char err[PLUGINVM_ERR_CAP];
    char script[] = "# comment\ntext 1 2 \"a\"\n\n   \n# more\nend";
    assert(run(script, err) == 0);
    assert(strcmp(g_log, "text 1 2 'a';") == 0);
    printf("ok: comments\n");
}

static void test_labels_and_goto(void) {
    char err[PLUGINVM_ERR_CAP];
    char script[] =
        "clear\n"
        "goto skip\n"
        "text 0 0 \"never\"\n"
        "label skip\n"
        "text 0 8 \"ran\"\n"
        "end\n";
    assert(run(script, err) == 0);
    assert(strstr(g_log, "'never'") == 0);
    assert(strstr(g_log, "'ran'") != 0);
    printf("ok: goto\n");
}

static void test_loop_with_delay(void) {
    char err[PLUGINVM_ERR_CAP];
    char script[] =
        "label top\n"
        "backlight 1\n"
        "delay 20\n"
        "backlight 0\n"
        "delay 30\n"
        "goto top\n";
    g_abort_after = 150;
    assert(run(script, err) == -2);
    g_abort_after = 0;
    assert(g_delay_total >= 100);
    assert(strstr(g_log, "bl1;") && strstr(g_log, "bl0;"));
    printf("ok: loop\n");
}

static void test_abort(void) {
    char err[PLUGINVM_ERR_CAP];
    char script[] = "label top\ndelay 50\ngoto top\n";
    g_abort_after = 100;
    assert(run(script, err) == -2);
    g_abort_after = 0;
    printf("ok: abort\n");
}

static void test_gpio(void) {
    char err[PLUGINVM_ERR_CAP];
    char script[] = "gpio_write B5 1\ngpio_write A0 0\nend";
    assert(run(script, err) == 0);
    assert(strstr(g_log, "gpio B5=1;") && strstr(g_log, "gpio A0=0;"));
    printf("ok: gpio\n");
}

static void test_errors(void) {
    char err[PLUGINVM_ERR_CAP];
    char bad[] = "frobnicate 1\n";
    assert(run(bad, err) == -1);
    assert(strcmp(err, "bad command") == 0);

    char badpin[] = "gpio_write Z99 1\n";
    assert(run(badpin, err) == -1);
    assert(strcmp(err, "bad pin") == 0);

    char badlabel[] = "goto nowhere\n";
    assert(run(badlabel, err) == -1);
    assert(strcmp(err, "unknown label") == 0);
    printf("ok: errors\n");
}

static void test_drawing(void) {
    char err[PLUGINVM_ERR_CAP];
    char script[] = "rect 1 2 3 4\nline 5 6 7 8\npixel 9 10\nend";
    assert(run(script, err) == 0);
    assert(strcmp(g_log, "rect 1 2 3 4;line 5 6 7 8;px 9 10;") == 0);
    printf("ok: drawing\n");
}

int main(void) {
    test_sequential();
    test_comments_and_blanks();
    test_labels_and_goto();
    test_loop_with_delay();
    test_abort();
    test_gpio();
    test_errors();
    test_drawing();
    printf("all vm tests passed\n");
    return 0;
}
