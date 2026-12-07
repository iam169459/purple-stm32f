#include "../include/stm32f411.h"

static void spin(volatile uint32_t n) {
    while (n--) {}
}

int main(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN;
    (void)RCC->AHB1ENR;
    gpio_mode(GPIOC, 13, GPIO_MODE_OUTPUT, GPIO_OTYPE_PP, GPIO_OSPEED_LOW, GPIO_PULL_NONE);
    gpio_mode(GPIOB, 2, GPIO_MODE_OUTPUT, GPIO_OTYPE_PP, GPIO_OSPEED_LOW, GPIO_PULL_NONE);
    gpio_mode(GPIOB, 0, GPIO_MODE_OUTPUT, GPIO_OTYPE_PP, GPIO_OSPEED_LOW, GPIO_PULL_NONE);
    gpio_mode(GPIOB, 1, GPIO_MODE_OUTPUT, GPIO_OTYPE_PP, GPIO_OSPEED_LOW, GPIO_PULL_NONE);
    gpio_mode(GPIOA, 4, GPIO_MODE_OUTPUT, GPIO_OTYPE_PP, GPIO_OSPEED_LOW, GPIO_PULL_NONE);
    gpio_mode(GPIOA, 0, GPIO_MODE_OUTPUT, GPIO_OTYPE_PP, GPIO_OSPEED_LOW, GPIO_PULL_NONE);
    for (;;) {
        gpio_toggle(GPIOC, 13);
        gpio_toggle(GPIOB, 2);
        gpio_toggle(GPIOB, 0);
        gpio_toggle(GPIOB, 1);
        gpio_toggle(GPIOA, 4);
        gpio_toggle(GPIOA, 0);
        spin(1500000);
    }
}
