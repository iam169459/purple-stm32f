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

static void tx(char c) {
    while (!(USART2->SR & (1u << 7))) {}
    USART2->DR = (uint8_t)c;
}

static void puts(const char* s) {
    while (*s) tx(*s++);
}

int main(void) {
    unsigned mask_a = 0xFFFFu & ~SKIP_A;
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN;
    (void)RCC->AHB1ENR;
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
    all_output(GPIOA, SKIP_A);
    all_output(GPIOB, 0);
    all_output(GPIOC, 0);
    gpio_mode(GPIOA, 2, GPIO_MODE_AF, GPIO_OTYPE_PP, GPIO_OSPEED_LOW, GPIO_PULL_NONE);
    gpio_af(GPIOA, 2, 7);
    USART2->BRR = 0x8AE;
    USART2->CR1 = (1u << 13) | (1u << 3);
    for (;;) {
        GPIOA->ODR |= mask_a;
        GPIOB->ODR = 0xFFFFu;
        GPIOC->ODR = 0xFFFFu;
        puts("PURPLE\r\n");
        spin(700000);
        GPIOA->ODR &= ~mask_a;
        GPIOB->ODR = 0u;
        GPIOC->ODR = 0u;
        puts("PURPLE\r\n");
        spin(700000);
    }
}
