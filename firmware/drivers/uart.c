#include "../include/stm32f411.h"
#include "uart.h"
#include "../src/system.h"

void uart_init(void) {
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
    gpio_mode(GPIOA, 2, GPIO_MODE_AF, GPIO_OTYPE_PP, GPIO_OSPEED_HIGH, GPIO_PULL_NONE);
    gpio_mode(GPIOA, 3, GPIO_MODE_AF, GPIO_OTYPE_PP, GPIO_OSPEED_HIGH, GPIO_PULL_UP);
    gpio_af(GPIOA, 2, GPIO_AF7);
    gpio_af(GPIOA, 3, GPIO_AF7);
    USART2->BRR = (SystemCoreClock / 2 + 57600) / 115200;
    USART2->CR1 = (1 << 13) | (1 << 3) | (1 << 2);
}

void uart_write(const uint8_t* p, uint32_t len) {
    for (uint32_t i = 0; i < len; i++) {
        while (!(USART2->SR & (1 << 7))) {}
        USART2->DR = p[i];
    }
}

void uart_puts(const char* s) {
    while (*s) {
        while (!(USART2->SR & (1 << 7))) {}
        USART2->DR = (uint8_t)*s++;
    }
}
