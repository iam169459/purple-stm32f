#include "pong.h"
#include "../engine/gui.h"
#include "../engine/ui.h"
#include "../src/system.h"

#define PONG_FIELD_X0 7
#define PONG_FIELD_Y0 27
#define PONG_FIELD_X1 120
#define PONG_FIELD_Y1 139
#define PONG_PAD_H 22
#define PONG_PAD_W 3
#define PONG_WIN_SCORE 5

static int g_pad_l;
static int g_pad_r;
static int g_ball_x;
static int g_ball_y;
static int g_dx;
static int g_dy;
static int g_score_l;
static int g_score_r;
static int g_serve;
static int g_over;
static uint32_t g_rng;

static unsigned pong_rnd(void) {
    g_rng ^= g_rng << 13;
    g_rng ^= g_rng >> 17;
    g_rng ^= g_rng << 5;
    return g_rng;
}

static void pong_serve(int dir) {
    g_ball_x = 60;
    g_ball_y = 70 + (int)(pong_rnd() % 20u);
    g_dx = 3 * dir;
    g_dy = (int)(pong_rnd() % 3u) - 1;
    if (g_dy == 0) g_dy = 1;
    g_serve = 20;
}

static void pong_reset(void) {
    g_pad_l = 72;
    g_pad_r = 72;
    g_score_l = 0;
    g_score_r = 0;
    g_over = 0;
    g_rng = millis() | 1;
    pong_serve(1);
}

static void pong_point(int left) {
    if (left) g_score_l++;
    else g_score_r++;
    if (g_score_l >= PONG_WIN_SCORE || g_score_r >= PONG_WIN_SCORE) {
        g_over = 1;
        return;
    }
    pong_serve(left ? 1 : -1);
}

static void pong_step(void) {
    if (g_over) return;
    if (g_serve > 0) {
        g_serve--;
        return;
    }
    int target = g_ball_y - PONG_PAD_H / 2;
    if (g_pad_r < target && g_pad_r + PONG_PAD_H < PONG_FIELD_Y1) g_pad_r += 2;
    else if (g_pad_r > target && g_pad_r > PONG_FIELD_Y0) g_pad_r -= 2;

    g_ball_x += g_dx;
    g_ball_y += g_dy;
    if (g_ball_y <= PONG_FIELD_Y0) { g_ball_y = PONG_FIELD_Y0; g_dy = -g_dy; }
    if (g_ball_y >= PONG_FIELD_Y1 - 2) { g_ball_y = PONG_FIELD_Y1 - 2; g_dy = -g_dy; }
    if (g_ball_x <= 12 && g_dx < 0) {
        if (g_ball_y + 2 >= g_pad_l && g_ball_y <= g_pad_l + PONG_PAD_H) {
            g_ball_x = 12;
            g_dx = 4;
            g_dy += (g_ball_y + 1 - (g_pad_l + PONG_PAD_H / 2)) / 8;
            if (g_dy == 0) g_dy = 1;
        }
    }
    if (g_ball_x >= PONG_FIELD_X1 - 5 && g_dx > 0) {
        if (g_ball_y + 2 >= g_pad_r && g_ball_y <= g_pad_r + PONG_PAD_H) {
            g_ball_x = PONG_FIELD_X1 - 5;
            g_dx = -4;
            g_dy += (g_ball_y + 1 - (g_pad_r + PONG_PAD_H / 2)) / 8;
            if (g_dy == 0) g_dy = 1;
        }
    }
    if (g_ball_x < PONG_FIELD_X0) pong_point(0);
    else if (g_ball_x > PONG_FIELD_X1) pong_point(1);
    if (g_dy > 3) g_dy = 3;
    if (g_dy < -3) g_dy = -3;
}

static void draw_score(void) {
    char buf[5];
    buf[0] = (char)('0' + g_score_l % 10);
    buf[1] = ':';
    buf[2] = (char)('0' + g_score_r % 10);
    buf[3] = 0;
    gui_text(56, 17, buf);
}

static void draw(void) {
    gui_clear();
    gui_text(4, 17, "PONG");
    draw_score();
    gui_rect(PONG_FIELD_X0 - 1, PONG_FIELD_Y0 - 1, PONG_FIELD_X1, PONG_FIELD_Y1);
    for (int y = PONG_FIELD_Y0 + 4; y < PONG_FIELD_Y1 - 4; y += 8) {
        gui_vline(63, y, y + 3);
    }
    gui_fill_rect(10, g_pad_l, 12, g_pad_l + PONG_PAD_H);
    gui_fill_rect(PONG_FIELD_X1 - 5, g_pad_r, PONG_FIELD_X1 - 3, g_pad_r + PONG_PAD_H);
    if (!g_over) gui_fill_rect(g_ball_x, g_ball_y, g_ball_x + 2, g_ball_y + 2);
    if (g_over) {
        gui_fill_round_rect(20, 64, 108, 100);
        gui_text_c(28, 72, g_score_l > g_score_r ? "YOU WIN!" : "CPU WINS", 0);
        gui_text_c(36, 86, "OK: RETRY", 0);
    }
    ui_hintbar("UP/DOWN:MOVE");
}

static void on_enter(void) {
    pong_reset();
    draw();
}

static void on_event(const Event* ev) {
    if (ev->type == EV_TICK) {
        pong_step();
        draw();
        return;
    }
    if (ev->type != EV_PRESS && ev->type != EV_REPEAT) return;
    if (ev->button == BTN_UP) {
        g_pad_l -= 5;
        if (g_pad_l < PONG_FIELD_Y0) g_pad_l = PONG_FIELD_Y0;
    } else if (ev->button == BTN_DOWN) {
        g_pad_l += 5;
        if (g_pad_l + PONG_PAD_H > PONG_FIELD_Y1) g_pad_l = PONG_FIELD_Y1 - PONG_PAD_H;
    } else if (ev->button == BTN_OK && g_over) {
        pong_reset();
    }
    draw();
}

const App app_pong = { "PONG", on_enter, on_event, 0 };
