#ifndef ENGINE_APP_H
#define ENGINE_APP_H

#include "../drivers/input.h"

typedef struct App {
    const char* name;
    void (*on_enter)(void);
    void (*on_event)(const Event* ev);
    void (*on_exit)(void);
} App;

const App* const* app_registry(int* count);

#endif
