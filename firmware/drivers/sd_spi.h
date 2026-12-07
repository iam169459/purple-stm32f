#ifndef DRIVERS_SD_SPI_H
#define DRIVERS_SD_SPI_H

#include <stdint.h>

#define SD_BLOCK_SIZE 512

typedef enum {
    SD_OK = 0,
    SD_NO_CARD,
    SD_TIMEOUT,
    SD_ERROR
} SdStatus;

SdStatus sd_init(void);
SdStatus sd_read_block(uint32_t lba, uint8_t* buf);
SdStatus sd_write_block(uint32_t lba, const uint8_t* buf);
int sd_present(void);

#endif
