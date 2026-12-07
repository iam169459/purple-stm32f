#include "fat.h"
#include "sd_spi.h"
#include <string.h>

static FatInfo g_fs;
static uint8_t g_sector[512];

static uint16_t le16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static uint32_t le32(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int read_sector(uint32_t lba) {
    return sd_read_block(lba, g_sector) == SD_OK;
}

FatStatus fat_mount(void) {
    uint8_t mbr[512];
    uint32_t part_lba = 0;
    if (sd_read_block(0, mbr) != SD_OK) return FAT_NO_FS;
    if (le16(mbr + 510) == 0xAA55 && mbr[450] >= 0x01 && mbr[450] <= 0x0C) {
        part_lba = le32(mbr + 454);
        if (sd_read_block(part_lba, mbr) != SD_OK) return FAT_NO_FS;
    }
    uint16_t bps = le16(mbr + 11);
    if (bps != 512 || le16(mbr + 510) != 0xAA55) return FAT_NO_FS;

    uint16_t reserved = le16(mbr + 14);
    uint8_t nfats = mbr[16];
    uint16_t root_entries = le16(mbr + 17);
    uint16_t spc = mbr[13];
    uint16_t sec_fat16 = le16(mbr + 22);
    uint32_t sec_fat32 = le32(mbr + 36);
    uint32_t total32 = le32(mbr + 32);
    uint16_t total16 = le16(mbr + 19);
    uint32_t total = total32 ? total32 : total16;
    if (nfats == 0 || spc == 0) return FAT_NO_FS;

    g_fs.bytes_per_sector = bps;
    g_fs.sectors_per_cluster = spc;
    g_fs.fat_sector = part_lba + reserved;
    g_fs.first_sector = part_lba;

    if (sec_fat32) {
        g_fs.fat_type = 32;
        g_fs.root_cluster = le32(mbr + 44);
        g_fs.root_dir_entries = 0;
        g_fs.cluster_count = total / spc;
        g_fs.data_start_sector = part_lba + reserved + nfats * sec_fat32;
    } else if (sec_fat16 && root_entries) {
        uint32_t root_sectors = ((uint32_t)root_entries * 32 + bps - 1) / bps;
        g_fs.fat_type = 16;
        g_fs.root_cluster = 0;
        g_fs.root_dir_entries = root_entries;
        g_fs.root_dir_sector = part_lba + reserved + nfats * sec_fat16;
        g_fs.data_start_sector = g_fs.root_dir_sector + root_sectors;
        g_fs.cluster_count = total / spc;
    } else {
        return FAT_NO_FS;
    }
    return FAT_OK;
}

static uint32_t fat_next_cluster(uint32_t cl) {
    uint32_t off = cl * 4;
    uint32_t lba = g_fs.fat_sector + off / 512;
    if (!read_sector(lba)) return 0x0FFFFFF8;
    if (g_fs.fat_type == 16) {
        uint32_t lba16 = g_fs.fat_sector + cl / 256;
        if (!read_sector(lba16)) return 0xFFF8;
        return le16(g_sector + (cl % 256) * 2);
    }
    return le32(g_sector + off % 512) & 0x0FFFFFFF;
}

static uint32_t cluster_to_lba(uint32_t cl) {
    return g_fs.data_start_sector + (cl - 2) * g_fs.sectors_per_cluster;
}

static int entry_is_end(const uint8_t* e) { return e[0] == 0x00; }
static int entry_is_free(const uint8_t* e) { return e[0] == 0xE5; }
static int entry_is_lfn(const uint8_t* e) { return (e[11] & 0x0F) == 0x0F; }
static int entry_is_dir(const uint8_t* e) { return e[11] & 0x10; }

static void entry_name(const uint8_t* e, char* out) {
    unsigned o = 0;
    for (unsigned i = 0; i < 8 && e[i] != ' '; i++) out[o++] = (char)e[i];
    if (e[8] != ' ') {
        out[o++] = '.';
        for (unsigned i = 8; i < 11 && e[i] != ' '; i++) out[o++] = (char)e[i];
    }
    out[o] = 0;
}

static int name_matches(const char* path_entry, const char* entry_name_out) {
    unsigned i = 0;
    for (; entry_name_out[i] && path_entry[i]; i++) {
        char a = path_entry[i], b = entry_name_out[i];
        if (a >= 'a' && a <= 'z') a = (char)(a - 32);
        if (b >= 'a' && b <= 'z') b = (char)(b - 32);
        if (a != b) return 0;
    }
    return path_entry[i] == 0 && entry_name_out[i] == 0;
}

typedef enum { LOOKUP_LIST, LOOKUP_OPEN } LookupMode;

static FatStatus dir_walk(const char* path, LookupMode mode, FatEntry* single, FatEntry* out, int* count) {
    uint32_t cluster = g_fs.root_cluster;
    char lfn_name[13];
    lfn_name[0] = 0;

    if (g_fs.fat_type == 16) {
        for (uint16_t i = 0; i < g_fs.root_dir_entries; i++) {
            uint32_t sec = g_fs.root_dir_sector + (i * 32) / 512;
            if ((i * 32) % 512 == 0 && !read_sector(sec)) return FAT_ERROR;
            const uint8_t* e = g_sector + (i * 32) % 512;
            if (entry_is_end(e)) break;
            if (entry_is_free(e) || e[11] == 0x0F) continue;
            entry_name(e, lfn_name);
            const char* last = path;
            if (path && *path) {
                const char* next = path;
                while (*next && *next != '/') next++;
                unsigned len = (unsigned)(next - path);
                char part[13];
                if (len >= sizeof(part)) continue;
                memcpy(part, path, len);
                part[len] = 0;
                if (!name_matches(part, lfn_name)) continue;
                last = 0;
            }
            if (mode == LOOKUP_LIST) {
                if (*count >= FAT_MAX_FILES) break;
                FatEntry* o = &out[(*count)++];
                memset(o, 0, sizeof(*o));
                memcpy(o->name, lfn_name, sizeof(o->name));
                o->attr = e[11];
                o->size = le32(e + 28);
                o->cluster = le16(e + 26) | ((uint32_t)le16(e + 20) << 16);
            } else if (last == 0 && single) {
                memset(single, 0, sizeof(*single));
                memcpy(single->name, lfn_name, sizeof(single->name));
                single->attr = e[11];
                single->size = le32(e + 28);
                single->cluster = le16(e + 26) | ((uint32_t)le16(e + 20) << 16);
                return FAT_OK;
            }
        }
        if (mode == LOOKUP_OPEN) return FAT_NOT_FOUND;
        return FAT_OK;
    }

    for (;;) {
        if (cluster < 2) return FAT_ERROR;
        for (uint8_t s = 0; s < g_fs.sectors_per_cluster; s++) {
            if (!read_sector(cluster_to_lba(cluster) + s)) return FAT_ERROR;
            for (unsigned o = 0; o < 512; o += 32) {
                const uint8_t* e = g_sector + o;
                if (entry_is_end(e)) goto done;
                if (entry_is_free(e)) continue;
                if (entry_is_lfn(e)) {
                    unsigned idx = (e[0] & 0x1F) - 1;
                    if (idx == 0) {
                        unsigned p = 0;
                        for (unsigned c = 1; c < 11; c += 2) lfn_name[p++] = (char)e[c];
                        for (unsigned c = 14; c < 26; c += 2) lfn_name[p++] = (char)e[c];
                        lfn_name[p] = 0;
                    }
                    continue;
                }
                entry_name(e, lfn_name);
                if (path && *path) {
                    const char* next = path;
                    while (*next && *next != '/') next++;
                    unsigned len = (unsigned)(next - path);
                    char part[13];
                    if (len >= sizeof(part)) continue;
                    memcpy(part, path, len);
                    part[len] = 0;
                    if (!name_matches(part, lfn_name)) continue;
                    if (entry_is_dir(e)) {
                        if (!next[0]) {
                            if (mode == LOOKUP_OPEN && single) {
                                memset(single, 0, sizeof(*single));
                                single->cluster = le16(e + 26) | ((uint32_t)le16(e + 20) << 16);
                                single->attr = e[11];
                                return FAT_OK;
                            }
                            return FAT_OK;
                        }
                        return dir_walk(next + 1, mode, single, out, count);
                    }
                    if (!next[0] && mode == LOOKUP_OPEN && single) {
                        memset(single, 0, sizeof(*single));
                        memcpy(single->name, lfn_name, sizeof(single->name));
                        single->attr = e[11];
                        single->size = le32(e + 28);
                        single->cluster = le16(e + 26) | ((uint32_t)le16(e + 20) << 16);
                        return FAT_OK;
                    }
                    continue;
                }
                if (mode == LOOKUP_LIST) {
                    if (*count >= FAT_MAX_FILES) { return FAT_OK; }
                    FatEntry* o = &out[(*count)++];
                    memset(o, 0, sizeof(*o));
                    memcpy(o->name, lfn_name, sizeof(o->name));
                    o->attr = e[11];
                    o->size = le32(e + 28);
                    o->cluster = le16(e + 26) | ((uint32_t)le16(e + 20) << 16);
                } else if (single) {
                    memset(single, 0, sizeof(*single));
                    memcpy(single->name, lfn_name, sizeof(single->name));
                    single->attr = e[11];
                    single->size = le32(e + 28);
                    single->cluster = le16(e + 26) | ((uint32_t)le16(e + 20) << 16);
                    return FAT_OK;
                }
            }
        }
        cluster = fat_next_cluster(cluster);
        if (cluster >= 0x0FFFFFF8 || cluster < 2) break;
    }
done:
    if (mode == LOOKUP_OPEN) return FAT_NOT_FOUND;
    return FAT_OK;
}

FatStatus fat_list_dir(const char* path, FatEntry* out, int* count) {
    *count = 0;
    if (g_fs.fat_type == 16 && path && *path) {
        FatEntry e;
        FatStatus st = dir_walk(path, LOOKUP_OPEN, &e, 0, count);
        if (st != FAT_OK) return st;
        return FAT_ERROR;
    }
    return dir_walk(path, LOOKUP_LIST, 0, out, count);
}

FatStatus fat_open(const char* path, FatFile* f) {
    FatEntry e;
    FatStatus st = dir_walk(path, LOOKUP_OPEN, &e, 0, 0);
    if (st != FAT_OK) return st;
    if (e.attr & 0x10) return FAT_IS_DIR;
    memset(f, 0, sizeof(*f));
    f->cluster = e.cluster;
    f->size = e.size;
    f->last_sector = 0xFFFFFFFF;
    return FAT_OK;
}

FatStatus fat_read(FatFile* f, uint8_t* out, uint32_t len, uint32_t* got) {
    *got = 0;
    while (*got < len) {
        if (f->pos >= f->size) return FAT_EOF;
        uint32_t sector = cluster_to_lba(f->cluster) + f->sector_in_cluster;
        if (sector != f->last_sector) {
            if (!read_sector(sector)) return FAT_ERROR;
            f->last_sector = sector;
        }
        uint32_t off = f->pos % 512;
        uint32_t avail = 512 - off;
        uint32_t remaining = f->size - f->pos;
        uint32_t want = len - *got;
        uint32_t n = avail < want ? avail : want;
        if (n > remaining) n = remaining;
        memcpy(out + *got, g_sector + off, n);
        *got += n;
        f->pos += n;
        f->sector_in_cluster++;
        if (f->sector_in_cluster >= g_fs.sectors_per_cluster) {
            f->sector_in_cluster = 0;
            f->cluster = fat_next_cluster(f->cluster);
            if (f->cluster < 2 || (g_fs.fat_type == 16 ? f->cluster >= 0xFFF8 : f->cluster >= 0x0FFFFFF8)) {
                if (f->pos < f->size) return FAT_ERROR;
            }
        }
        f->last_sector = 0xFFFFFFFF;
    }
    return FAT_OK;
}
