#ifndef SYSTEM_H
#define SYSTEM_H

#include <stdint.h>

extern uint32_t SystemCoreClock;

void system_init(void);
uint32_t millis(void);
void delay_ms(uint32_t ms);

#endif
