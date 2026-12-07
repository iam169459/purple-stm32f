#include <stdio.h>
#include "../drivers/st7735_init.h"

static int g_fail;

#define CHECK(cond, msg) do { \
    if (!(cond)) { printf("FAIL: %s\n", msg); g_fail++; } \
} while (0)

int main(void) {
    CHECK(ST7735_INIT_SEQ_LEN >= 10, "init sequence too short");

    CHECK(st7735_init_seq[0].cmd == ST7735_SWRESET, "first command must be SWRESET");
    CHECK(st7735_init_seq[0].delay_ms >= 120, "SWRESET delay must be >= 120ms");

    CHECK(st7735_init_seq[1].cmd == ST7735_SLPOUT, "second command must be SLPOUT");
    CHECK(st7735_init_seq[1].delay_ms >= 120, "SLPOUT delay must be >= 120ms");

    int colmod_found = 0, madctl_found = 0;
    for (unsigned i = 0; i < ST7735_INIT_SEQ_LEN; i++) {
        const st7735_cmd_t *c = &st7735_init_seq[i];
        CHECK(c->len <= 4, "command payload exceeds data[4] capacity");
        if (c->cmd == ST7735_COLMOD) {
            colmod_found = 1;
            CHECK(c->data[0] == 0x05, "COLMOD must select 16-bit RGB565 (0x05)");
        }
        if (c->cmd == ST7735_MADCTL) {
            madctl_found = 1;
            CHECK((c->data[0] & 0x20) == 0, "MADCTL MV bit must be clear (portrait orientation)");
        }
        if (c->cmd == ST7735_DISPON) {
            CHECK(i == ST7735_INIT_SEQ_LEN - 1, "DISPON must be the last init command");
        }
    }
    CHECK(colmod_found, "init sequence must set COLMOD");
    CHECK(madctl_found, "init sequence must set MADCTL");

    CHECK(st7735_init_seq[ST7735_INIT_SEQ_LEN - 1].cmd == ST7735_DISPON,
          "display must end the sequence powered on");

    if (g_fail == 0) {
        printf("test_lcd: all %u init commands ok\n", (unsigned)ST7735_INIT_SEQ_LEN);
        return 0;
    }
    printf("test_lcd: %d failure(s)\n", g_fail);
    return 1;
}
