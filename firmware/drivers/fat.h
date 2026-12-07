#ifndef DRIVERS_FAT_H
#define DRIVERS_FAT_H

#include <stdint.h>

#define FAT_MAX_PATH 128
#define FAT_MAX_FILES 32

typedef enum {
    FAT_OK = 0,
    FAT_NO_FS,
    FAT_NOT_FOUND,
    FAT_IS_DIR,
    FAT_EOF,
    FAT_ERROR
} FatStatus;

typedef struct {
    uint32_t first_sector;
    uint32_t root_dir_sector;
    uint16_t root_dir_entries;
    uint16_t bytes_per_sector;
    uint8_t  sectors_per_cluster;
    uint32_t fat_sector;
    uint32_t data_start_sector;
    uint8_t  fat_type;
    uint32_t root_cluster;
    uint32_t cluster_count;
} FatInfo;

typedef struct {
    char     name[13];
    uint8_t  attr;
    uint32_t size;
    uint32_t cluster;
} FatEntry;

typedef struct {
    uint32_t cluster;
    uint32_t pos;
    uint32_t size;
    uint8_t  sector_in_cluster;
    uint32_t last_sector;
    uint8_t  buf[512];
} FatFile;

FatStatus fat_mount(void);
FatStatus fat_list_dir(const char* path, FatEntry* out, int* count);
FatStatus fat_open(const char* path, FatFile* f);
FatStatus fat_read(FatFile* f, uint8_t* out, uint32_t len, uint32_t* got);

#endif
