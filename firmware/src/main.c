#include "../include/stm32f411.h"
#include "system.h"
#include "splash.h"
#include "../drivers/st7735.h"
#include "../drivers/spi.h"
#include "../drivers/input.h"
#include "../drivers/uart.h"
#include "../drivers/led.h"
#include "../engine/kernel.h"
#include "../engine/gui.h"
#include "../engine/storage.h"
#include "../apps/menu.h"
#include "../apps/about.h"

int main(void) {
    irq_disable();
    system_init();
    irq_enable();
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN;
    (void)RCC->AHB1ENR;
    led_init();
    for (int i = 0; i < 3; i++) {
        led_set(1);
        delay_ms(100);
        led_set(0);
        delay_ms(100);
    }
    spi1_init();
    lcd_init();
    lcd_backlight(1);
    input_init();
    uart_init();
    uart_puts("purple: boot\r\n");
    splash_run();

    if (storage_mount()) {
        uart_puts("purple: sd mounted\r\n");
    } else {
        gui_text(16, 110, "no sd / no fat");
        gui_flush();
        delay_ms(800);
    }

    gui_clear();
    kernel_start(&app_menu);
    kernel_start(&app_about);
    kernel_run();
    return 0;
}
