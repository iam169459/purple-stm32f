#ifndef DRIVERS_SPI_H
#define DRIVERS_SPI_H

#include <stdint.h>

void spi1_init(void);
uint8_t spi1_xfer(uint8_t b);
void spi1_write(const uint8_t* p, uint32_t len);

#endif
