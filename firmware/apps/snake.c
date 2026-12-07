#include "snake.h"
#include "../engine/gui.h"
#include "../engine/ui.h"
#include "../src/system.h"
#include <string.h>

#define CELL 8
#define COLS 14
#define ROWS 14
#define FIELD_X0 7
#define FIELD_Y0 27
#define FIELD_X1 (FIELD_X0 + COLS * CELL)
#define FIELD_Y1 (FIELD_Y0 + ROWS * CELL)
#define MAX_BODY 60
#define MOVE_TICKS 4

typedef struct {
    int x;
    int y;
} Cell;

static Cell g_body[MAX_BODY];
static int g_len;
static int g_dir;
static Cell g_food;
static int g_dead;
static int g_moves;
static uint32_t g_rng;

static unsigned snake_rnd(void) {
    g_rng ^= g_rng << 13;
    g_rng ^= g_rng >> 17;
    g_rng ^= g_rng << 5;
    return g_rng;
}

static int on_body(int cx, int cy) {
    for (int i = 0; i < g_len; i++) {
        if (g_body[i].x == cx && g_body[i].y == cy) return 1;
    }
    return 0;
}

static void place_food(void) {
    for (int tries = 0; tries < 200; tries++) {
        int cx = (int)(snake_rnd() % (unsigned)COLS);
        int cy = (int)(snake_rnd() % (unsigned)ROWS);
        if (!on_body(cx, cy)) {
            g_food.x = cx;
            g_food.y = cy;
            return;
        }
    }
    for (int cy = 0; cy < ROWS; cy++) {
        for (int cx = 0; cx < COLS; cx++) {
            if (!on_body(cx, cy)) {
                g_food.x = cx;
                g_food.y = cy;
                return;
            }
        }
    }
}

static void snake_reset(void) {
    g_len = 3;
    for (int i = 0; i < g_len; i++) {
        g_body[i].x = 5 - i;
        g_body[i].y = 7;
    }
    g_dir = 1;
    g_dead = 0;
    g_moves = 0;
    g_rng = millis() | 1;
    place_food();
}

static void snake_step(void) {
    if (g_dead) return;
    g_moves++;
    if (g_moves % MOVE_TICKS) return;
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    Cell head = { g_body[0].x + dx[g_dir], g_body[0].y + dy[g_dir] };
    if (head.x < 0 || head.x >= COLS || head.y < 0 || head.y >= ROWS ||
        on_body(head.x, head.y)) {
        g_dead = 1;
        return;
    }
    int grow = (head.x == g_food.x && head.y == g_food.y);
    if (grow && g_len < MAX_BODY) g_len++;
    for (int i = g_len - 1; i > 0; i--) g_body[i] = g_body[i - 1];
    g_body[0] = head;
    if (grow) place_food();
}

static void draw(void) {
    gui_clear();
    gui_text(4, 17, "SNAKE");
    {
        char buf[5];
        unsigned v = (unsigned)(g_len - 3);
        int o = 0;
        char d[5];
        int n = 0;
        if (!v) buf[o++] = '0';
        while (v) { d[n++] = (char)('0' + v % 10u); v /= 10u; }
        while (n) buf[o++] = d[--n];
        buf[o] = 0;
        gui_text(GUI_W - 6 - gui_text_width(buf), 17, buf);
    }
    gui_rect(FIELD_X0 - 1, FIELD_Y0 - 1, FIELD_X1, FIELD_Y1);
    gui_fill_rect(FIELD_X0 + g_food.x * CELL + 2, FIELD_Y0 + g_food.y * CELL + 2,
                  FIELD_X0 + g_food.x * CELL + 5, FIELD_Y0 + g_food.y * CELL + 5);
    for (int i = 0; i < g_len; i++) {
        int x = FIELD_X0 + g_body[i].x * CELL;
        int y = FIELD_Y0 + g_body[i].y * CELL;
        if (i == 0) gui_fill_rect(x + 1, y + 1, x + 6, y + 6);
        else gui_rect(x + 2, y + 2, x + 5, y + 5);
    }
    if (g_dead) {
        gui_fill_round_rect(24, 64, 104, 100);
        gui_text_c(32, 72, "GAME OVER", 0);
        gui_text_c(36, 86, "OK: RETRY", 0);
    }
    ui_hintbar("OK:TURN");
}

static void on_enter(void) {
    snake_reset();
    draw();
}

static void on_event(const Event* ev) {
    if (ev->type == EV_TICK) {
        snake_step();
        draw();
        return;
    }
    if (ev->type != EV_PRESS) return;
    if (ev->button == BTN_OK) {
        if (g_dead) snake_reset();
        else g_dir = (g_dir + 1) & 3;
    } else if (ev->button == BTN_UP) {
        if (g_dir != 2) g_dir = 0;
    } else if (ev->button == BTN_DOWN) {
        if (g_dir != 0) g_dir = 2;
    }
    draw();
}

const App app_snake = { "SNAKE", on_enter, on_event, 0 };
