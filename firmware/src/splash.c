#include "../include/stm32f411.h"
#include "system.h"
#include "../drivers/st7735.h"
#include "../engine/gui.h"
#include "splash.h"

#define STEPS 12

void splash_run(void) {
    for (int step = 0; step <= STEPS; step++) {
        gui_clear();
        gui_round_rect(0, 16, GUI_W - 1, GUI_H - 13);
        int lw = gui_text_width("PURPLE") * 2;
        gui_text_scaled((GUI_W - lw) / 2, 34, "PURPLE", 2);
        gui_text((GUI_W - gui_text_width("multitool")) / 2, 58, "multitool");

        int bx = 20, by = 90, bw = GUI_W - 41, bh = 12;
        gui_round_rect(bx, by, bx + bw, by + bh);
        int fill = (bw - 4) * step / STEPS;
        if (fill > 0) gui_fill_round_rect(bx + 2, by + 2, bx + 2 + fill, by + bh - 2);

        if (step >= STEPS / 2) {
            gui_text((GUI_W - gui_text_width("booting...")) / 2, 112, "booting...");
        }
        gui_flush();
        delay_ms(28);
    }
}
