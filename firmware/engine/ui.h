#ifndef ENGINE_UI_H
#define ENGINE_UI_H

typedef struct {
    int battery_pct;
    int sd_mounted;
} UiStatus;

void ui_statusbar(const char* title, const UiStatus* st);
void ui_hintbar(const char* hints);

#endif
