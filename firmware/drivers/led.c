#include "../include/stm32f411.h"
#include "led.h"

#ifndef STATUS_LED_ACTIVE_LOW
#define STATUS_LED_ACTIVE_LOW 1
#endif

#define LED_PORT GPIOC
#define LED_PIN  13

#if STATUS_LED_ACTIVE_LOW
#define LED_ON(v)  ((v) ? 0 : 1)
#else
#define LED_ON(v)  ((v) ? 1 : 0)
#endif

void led_init(void) {
    gpio_mode(LED_PORT, LED_PIN, GPIO_MODE_OUTPUT, GPIO_OTYPE_PP, GPIO_OSPEED_LOW, GPIO_PULL_NONE);
    led_set(0);
}

void led_set(int on) {
    gpio_write(LED_PORT, LED_PIN, LED_ON(on));
}

void led_toggle(void) {
    gpio_toggle(LED_PORT, LED_PIN);
}
