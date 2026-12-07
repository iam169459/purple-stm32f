#ifndef ENGINE_PLUGINVM_H
#define ENGINE_PLUGINVM_H

#include <stdint.h>

typedef struct {
    void (*clear)(void);
    void (*text)(int x, int y, const char* s);
    void (*pixel)(int x, int y);
    void (*rect)(int x0, int y0, int x1, int y1);
    void (*line)(int x0, int y0, int x1, int y1);
    void (*flush)(void);
    void (*delay)(int ms);
    void (*backlight)(int on);
    void (*gpio_write)(int port, int pin, int val);
    int  (*gpio_read)(int port, int pin);
    void (*status)(const char* s);
    int  (*aborted)(void);
} PluginVmHooks;

#define PLUGINVM_ERR_CAP 64

int pluginvm_exec(char* script, const PluginVmHooks* hooks, char* err, int err_cap);

#endif
