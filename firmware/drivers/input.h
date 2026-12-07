#ifndef DRIVERS_INPUT_H
#define DRIVERS_INPUT_H

#include <stdint.h>

typedef enum {
    BTN_UP = 0,
    BTN_DOWN,
    BTN_OK,
    BTN_BACK,
    BTN_COUNT
} Button;

typedef enum {
    EV_NONE = 0,
    EV_PRESS,
    EV_RELEASE,
    EV_REPEAT,
    EV_TICK
} EventType;

typedef struct {
    EventType type;
    Button button;
} Event;

void input_init(void);
int input_pop(Event* ev);
void input_scan(void);

#endif
