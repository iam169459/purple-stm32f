#include "storage.h"
#include "../drivers/sd_spi.h"
#include <string.h>

static int g_ready;

int storage_mount(void) {
    g_ready = 0;
    if (sd_init() != SD_OK) return 0;
    if (fat_mount() != FAT_OK) return 0;
    g_ready = 1;
    return 1;
}

int storage_ready(void) { return g_ready; }

FatStatus storage_list(FatEntry* out, int* count) {
    if (!g_ready) return FAT_NO_FS;
    return fat_list_dir(0, out, count);
}

FatStatus storage_open(const char* path, FatFile* f) {
    if (!g_ready) return FAT_NO_FS;
    return fat_open(path, f);
}

FatStatus storage_read(FatFile* f, uint8_t* out, uint32_t len, uint32_t* got) {
    return fat_read(f, out, len, got);
}

int storage_read_all(const char* path, uint8_t* buf, uint32_t cap) {
    FatFile f;
    if (storage_open(path, &f) != FAT_OK) return -1;
    if (f.size > cap) return -1;
    uint32_t got = 0;
    FatStatus st = fat_read(&f, buf, f.size, &got);
    if (st != FAT_OK && st != FAT_EOF) return -1;
    buf[got] = 0;
    return (int)got;
}
