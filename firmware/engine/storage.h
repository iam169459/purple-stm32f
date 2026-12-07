#ifndef ENGINE_STORAGE_H
#define ENGINE_STORAGE_H

#include "../drivers/fat.h"

int storage_mount(void);
int storage_ready(void);
FatStatus storage_list(FatEntry* out, int* count);
FatStatus storage_open(const char* path, FatFile* f);
FatStatus storage_read(FatFile* f, uint8_t* out, uint32_t len, uint32_t* got);
int storage_read_all(const char* path, uint8_t* buf, uint32_t cap);

#endif
