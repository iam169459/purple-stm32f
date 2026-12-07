#include "../include/stm32f411.h"

#define SKIP_A ((1u << 13) | (1u << 14))

static void spin(volatile uint32_t n) {
    while (n--) {}
}

static void all_output(GPIO_TypeDef* p, unsigned skip) {
    unsigned i;
    for (i = 0; i < 16; i++) {
        if (skip & (1u << i)) continue;
        gpio_mode(p, i, GPIO_MODE_OUTPUT, GPIO_OTYPE_PP, GPIO_OSPEED_LOW, GPIO_PULL_NONE);
    }
}

int main(void) {
    unsigned mask_a = 0xFFFFu & ~SKIP_A;
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN;
    (void)RCC->AHB1ENR;
    all_output(GPIOA, SKIP_A);
    all_output(GPIOB, 0);
    all_output(GPIOC, 0);
    for (;;) {
        GPIOA->ODR |= mask_a;
        GPIOB->ODR = 0xFFFFu;
        GPIOC->ODR = 0xFFFFu;
        spin(700000);
        GPIOA->ODR &= ~mask_a;
        GPIOB->ODR = 0u;
        GPIOC->ODR = 0u;
        spin(700000);
    }
}
