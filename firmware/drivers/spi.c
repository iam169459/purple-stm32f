#include "../include/stm32f411.h"
#include "spi.h"

void spi1_init(void) {
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
    gpio_mode(GPIOA, 5, GPIO_MODE_AF, GPIO_OTYPE_PP, GPIO_OSPEED_HIGH, GPIO_PULL_NONE);
    gpio_mode(GPIOA, 6, GPIO_MODE_AF, GPIO_OTYPE_PP, GPIO_OSPEED_HIGH, GPIO_PULL_UP);
    gpio_mode(GPIOA, 7, GPIO_MODE_AF, GPIO_OTYPE_PP, GPIO_OSPEED_HIGH, GPIO_PULL_NONE);
    gpio_af(GPIOA, 5, GPIO_AF5);
    gpio_af(GPIOA, 6, GPIO_AF5);
    gpio_af(GPIOA, 7, GPIO_AF5);
    SPI1->CR1 = 0;
    SPI1->CR1 = (4 << 3) | (1 << 2) | (1 << 8) | (1 << 9);
    SPI1->CR2 = 0;
    SPI1->CR1 |= (1 << 6);
}

uint8_t spi1_xfer(uint8_t b) {
    while (!(SPI1->SR & (1 << 1))) {}
    *(volatile uint8_t*)&SPI1->DR = b;
    while (!(SPI1->SR & (1 << 0))) {}
    return *(volatile uint8_t*)&SPI1->DR;
}

void spi1_write(const uint8_t* p, uint32_t len) {
    while (!(SPI1->SR & (1 << 1))) {}
    for (uint32_t i = 0; i < len; i++) {
        *(volatile uint8_t*)&SPI1->DR = p[i];
        while (!(SPI1->SR & (1 << 0))) {}
    }
    while (SPI1->SR & (1 << 7)) {}
}
