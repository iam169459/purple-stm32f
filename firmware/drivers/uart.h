#ifndef DRIVERS_UART_H
#define DRIVERS_UART_H

#include <stdint.h>

void uart_init(void);
void uart_write(const uint8_t* p, uint32_t len);
void uart_puts(const char* s);

#endif
