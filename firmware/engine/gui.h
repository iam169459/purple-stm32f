#ifndef ENGINE_GUI_H
#define ENGINE_GUI_H

#include <stdint.h>

#define GUI_W 128
#define GUI_H 160

void gui_clear(void);
void gui_pixel(int x, int y, int on);
void gui_hline(int x0, int x1, int y);
void gui_hline_c(int x0, int x1, int y, int on);
void gui_vline(int x, int y0, int y1);
void gui_vline_c(int x, int y0, int y1, int on);
void gui_rect(int x0, int y0, int x1, int y1);
void gui_rect_c(int x0, int y0, int x1, int y1, int on);
void gui_round_rect(int x0, int y0, int x1, int y1);
void gui_round_rect_c(int x0, int y0, int x1, int y1, int on);
void gui_line(int x0, int y0, int x1, int y1);
void gui_fill_rect(int x0, int y0, int x1, int y1);
void gui_fill_rect_c(int x0, int y0, int x1, int y1, int on);
void gui_fill_round_rect(int x0, int y0, int x1, int y1);
void gui_fill_round_rect_c(int x0, int y0, int x1, int y1, int on);
void gui_invert_rect(int x0, int y0, int x1, int y1);
void gui_draw_bitmap(int x, int y, int w, int h, const uint8_t* bmp, int invert);
void gui_text(int x, int y, const char* s);
void gui_text_c(int x, int y, const char* s, int on);
void gui_text_inv(int x, int y, const char* s);
void gui_text_scaled(int x, int y, const char* s, int scale);
int  gui_text_width(const char* s);
void gui_scrollbar(int x, int y, int h, int items, int visible, int offset);
void gui_flush(void);
void gui_set_dirty(void);
void gui_offscreen_begin(void);
void gui_offscreen_end(void);

#endif
