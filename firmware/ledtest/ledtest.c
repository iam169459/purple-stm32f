#include "../include/stm32f411.h"

static void spin(volatile uint32_t n) {
    while (n--) {}
}

int main(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    (void)RCC->AHB1ENR;
    gpio_mode(GPIOC, 13, GPIO_MODE_OUTPUT, GPIO_OTYPE_PP, GPIO_OSPEED_LOW, GPIO_PULL_NONE);
    for (;;) {
        gpio_toggle(GPIOC, 13);
        spin(1500000);
    }
}
