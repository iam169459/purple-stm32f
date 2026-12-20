#ifndef SIM_HW_H
#define SIM_HW_H

#include <stdint.h>

void sim_reset(void);
void sim_button_set(int button, int pressed);
int sim_spi_byte_count(void);
int sim_reset_count(void);
int sim_display_on(void);
int sim_backlight(void);
int sim_inverted(void);
uint8_t sim_madctl(void);
uint8_t sim_colmod(void);
uint16_t sim_pixel(int x, int y);
int sim_save_ppm(const char* path);

#endif
