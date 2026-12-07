#ifndef ENGINE_GUI_H
#define ENGINE_GUI_H

#include <stdint.h>

#define GUI_W 128
#define GUI_H 160

void gui_clear(void);
void gui_pixel(int x, int y, int on);
void gui_hline(int x0, int x1, int y);
void gui_vline(int x, int y0, int y1);
void gui_rect(int x0, int y0, int x1, int y1);
void gui_line(int x0, int y0, int x1, int y1);
void gui_fill_rect(int x0, int y0, int x1, int y1);
void gui_text(int x, int y, const char* s);
void gui_text_inv(int x, int y, const char* s);
int  gui_text_width(const char* s);
void gui_flush(void);
void gui_set_dirty(void);
void gui_offscreen_begin(void);
void gui_offscreen_end(void);

#endif
