#ifndef ENGINE_KERNEL_H
#define ENGINE_KERNEL_H

#include "app.h"

void kernel_start(const App* app);
void kernel_stop(void);
int  kernel_depth(void);
void kernel_run(void);
void kernel_draw_statusbar(const char* title);

#endif
