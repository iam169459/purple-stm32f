#include "../include/stm32f411.h"
#include "system.h"

uint32_t SystemCoreClock = 48000000;
static volatile uint32_t g_ticks;

void SysTick_Handler(void) { g_ticks++; }

static void clock_init(void) {
    RCC->CR |= RCC_CR_HSION;
    while (!(RCC->CR & RCC_CR_HSIRDY)) {}
    RCC->CFGR = RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_PPRE2_DIV1;
    FLASH_R->ACR = FLASH_ACR_LATENCY(1) | FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN;
    RCC->CFGR &= ~RCC_CFGR_SW_PLL;
    while (RCC->CFGR & RCC_CFGR_SWS_PLL) {}
    RCC->CR &= ~RCC_CR_PLLON;
    while (RCC->CR & RCC_CR_PLLRDY) {}
    RCC->PLLCFGR = RCC_PLLCFGR_PLLM(16) | RCC_PLLCFGR_PLLN(192) |
                   RCC_PLLCFGR_PLLP(4) | RCC_PLLCFGR_PLLSRC_HSI | RCC_PLLCFGR_PLLQ(4);
    RCC->CR |= RCC_CR_PLLON;
    unsigned timeout = 1000000;
    while (!(RCC->CR & RCC_CR_PLLRDY)) {
        if (--timeout == 0) {
            SystemCoreClock = 16000000;
            return;
        }
    }
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    timeout = 1000000;
    while ((RCC->CFGR & RCC_CFGR_SWS_PLL) != RCC_CFGR_SWS_PLL) {
        if (--timeout == 0) {
            SystemCoreClock = 16000000;
            return;
        }
    }
    SystemCoreClock = 48000000;
}

void system_init(void) {
    clock_init();
    SYSTICK->LOAD = (SystemCoreClock / 1000) - 1;
    SYSTICK->VAL = 0;
    SYSTICK->CTRL = 7;
    dsb();
    isb();
}

uint32_t millis(void) { return g_ticks; }

void delay_ms(uint32_t ms) {
    while (ms--) {
        volatile uint32_t n = SystemCoreClock / 5000u;
        while (n--) {}
    }
}
