#include "../include/stm32f411.h"
#include "input.h"
#include "../src/system.h"

#define DEBOUNCE_MS   20
#define REPEAT_DELAY  500
#define REPEAT_RATE   100

typedef struct {
    GPIO_TypeDef* port;
    unsigned pin;
} BtnPin;

static const BtnPin g_pins[BTN_COUNT] = {
    { GPIOB, 12 },
    { GPIOB, 13 },
    { GPIOB, 14 },
    { GPIOB, 15 },
};

static struct {
    uint8_t stable;
    uint8_t last_raw;
    uint8_t debouncing;
    uint32_t debounce_start;
    uint32_t repeat_start;
    uint32_t next_repeat;
} g_btn[BTN_COUNT];

static struct {
    Event buf[16];
    uint8_t head, tail;
} g_queue;

static void push_event(EventType t, Button b) {
    uint8_t next = (uint8_t)((g_queue.head + 1) % 16);
    if (next == g_queue.tail) return;
    g_queue.buf[g_queue.head] = (Event){ t, b };
    g_queue.head = next;
}

void input_init(void) {
    for (unsigned i = 0; i < BTN_COUNT; i++) {
        gpio_mode(g_pins[i].port, g_pins[i].pin, GPIO_MODE_INPUT, GPIO_OTYPE_PP,
                  GPIO_OSPEED_LOW, GPIO_PULL_UP);
    }
}

void input_scan(void) {
    uint32_t now = millis();
    for (unsigned i = 0; i < BTN_COUNT; i++) {
        int raw = gpio_read(g_pins[i].port, g_pins[i].pin) == 0;
        if (g_btn[i].debouncing) {
            if ((uint8_t)raw != g_btn[i].last_raw) {
                g_btn[i].debounce_start = now;
                g_btn[i].last_raw = (uint8_t)raw;
            } else if (now - g_btn[i].debounce_start >= DEBOUNCE_MS) {
                g_btn[i].debouncing = 0;
                if ((uint8_t)raw != g_btn[i].stable) {
                    g_btn[i].stable = (uint8_t)raw;
                    if (raw) {
                        g_btn[i].repeat_start = now;
                        g_btn[i].next_repeat = now + REPEAT_DELAY;
                        push_event(EV_PRESS, (Button)i);
                    } else {
                        push_event(EV_RELEASE, (Button)i);
                    }
                }
            }
        } else if ((uint8_t)raw != g_btn[i].stable) {
            g_btn[i].debouncing = 1;
            g_btn[i].last_raw = (uint8_t)raw;
            g_btn[i].debounce_start = now;
        } else if (g_btn[i].stable && now >= g_btn[i].next_repeat) {
            push_event(EV_REPEAT, (Button)i);
            g_btn[i].next_repeat = now + REPEAT_RATE;
        }
    }
}

int input_pop(Event* ev) {
    if (g_queue.tail == g_queue.head) return 0;
    *ev = g_queue.buf[g_queue.tail];
    g_queue.tail = (uint8_t)((g_queue.tail + 1) % 16);
    return 1;
}
