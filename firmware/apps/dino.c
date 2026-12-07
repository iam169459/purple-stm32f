#include "dino.h"
#include "../engine/gui.h"
#include "../engine/ui.h"
#include "../src/system.h"

#define GROUND_Y 142
#define DINO_X 14
#define DINO_W 10
#define DINO_H 13
#define GRAVITY 1
#define JUMP_V -5

typedef struct {
    int x;
    int h;
    int active;
} Obstacle;

static int g_y;
static int g_vy;
static int g_speed;
static unsigned g_score;
static Obstacle g_obs;
static int g_dead;
static uint32_t g_rng;

static unsigned dino_rnd(void) {
    g_rng ^= g_rng << 13;
    g_rng ^= g_rng >> 17;
    g_rng ^= g_rng << 5;
    return g_rng;
}

static void dino_reset(void) {
    g_y = GROUND_Y - DINO_H;
    g_vy = 0;
    g_speed = 3;
    g_score = 0;
    g_dead = 0;
    g_obs.x = 150;
    g_obs.h = 12;
    g_obs.active = 1;
    g_rng = millis() | 1;
}

static void spawn(void) {
    g_obs.x = GUI_W + 10 + (int)(dino_rnd() % 40u);
    g_obs.h = 8 + (int)(dino_rnd() % 10u);
    g_obs.active = 1;
}

static void dino_step(void) {
    if (g_dead) return;
    if (g_vy != 0 || g_y < GROUND_Y - DINO_H) {
        g_vy += GRAVITY;
        g_y += g_vy;
        if (g_y >= GROUND_Y - DINO_H) {
            g_y = GROUND_Y - DINO_H;
            g_vy = 0;
        }
    }
    g_obs.x -= g_speed;
    if (g_obs.x + 6 < 0) spawn();
    g_score++;
    if (g_speed < 6 && (g_score % 200) == 0) g_speed++;
    if (g_obs.active && g_obs.x < DINO_X + DINO_W && g_obs.x + 6 > DINO_X &&
        g_y + DINO_H > GROUND_Y - g_obs.h) {
        g_dead = 1;
    }
}

static void draw_dino(int jump) {
    gui_fill_rect(DINO_X, g_y, DINO_X + DINO_W - 1, g_y + DINO_H - 4);
    gui_pixel(DINO_X + DINO_W - 2, g_y + 2, 0);
    if (!jump) {
        gui_vline(DINO_X + 2, GROUND_Y - 3, GROUND_Y);
        gui_vline(DINO_X + DINO_W - 3, GROUND_Y - 3, GROUND_Y);
    } else {
        gui_hline(DINO_X, DINO_X + 3, g_y + DINO_H - 1);
        gui_hline(DINO_X + DINO_W - 4, DINO_X + DINO_W - 1, g_y + DINO_H - 1);
    }
}

static void draw(void) {
    gui_clear();
    gui_text(4, 17, "DINO");
    {
        char buf[6];
        unsigned v = g_score / 10u;
        int o = 0;
        char d[6];
        int n = 0;
        if (!v) buf[o++] = '0';
        while (v) { d[n++] = (char)('0' + v % 10u); v /= 10u; }
        while (n) buf[o++] = d[--n];
        buf[o] = 0;
        gui_text(GUI_W - 6 - gui_text_width(buf), 17, buf);
    }
    gui_hline(0, GUI_W - 1, GROUND_Y + 1);
    gui_hline(0, GUI_W - 1, GROUND_Y + 2);
    draw_dino(g_y < GROUND_Y - DINO_H);
    if (g_obs.active) {
        gui_fill_rect(g_obs.x, GROUND_Y - g_obs.h, g_obs.x + 5, GROUND_Y);
        gui_vline(g_obs.x + 7, GROUND_Y - g_obs.h / 2, GROUND_Y);
    }
    if (g_dead) {
        gui_fill_round_rect(24, 60, 104, 96);
        gui_text_c(32, 68, "GAME OVER", 0);
        gui_text_c(36, 82, "OK: RETRY", 0);
    }
    ui_hintbar("UP:JUMP  OK:RETRY");
}

static void on_enter(void) {
    dino_reset();
    draw();
}

static void on_event(const Event* ev) {
    if (ev->type == EV_TICK) {
        dino_step();
        draw();
        return;
    }
    if (ev->type != EV_PRESS && ev->type != EV_REPEAT) return;
    if (ev->button == BTN_UP && !g_dead && g_vy == 0 && g_y >= GROUND_Y - DINO_H) {
        g_vy = JUMP_V;
        g_y--;
    } else if (ev->button == BTN_OK && g_dead) {
        dino_reset();
    }
    draw();
}

const App app_dino = { "DINO", on_enter, on_event, 0 };
