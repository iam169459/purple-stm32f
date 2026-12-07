#ifndef STM32F411_H
#define STM32F411_H

#include <stdint.h>

#define REG32(addr) (*(volatile uint32_t*)(addr))
#define REG16(addr) (*(volatile uint16_t*)(addr))
#define REG8(addr)  (*(volatile uint8_t*)(addr))

typedef struct {
    volatile uint32_t MODER, OTYPER, OSPEEDR, PUPDR, IDR, ODR, BSRR, LCKR, AFRL, AFRH;
} GPIO_TypeDef;

typedef struct {
    volatile uint32_t CR1, CR2, SR, DR;
} SPI_TypeDef;

typedef struct {
    volatile uint32_t SR, DR, BRR, CR1, CR2, CR3, GTPR;
} USART_TypeDef;

typedef struct {
    volatile uint32_t CR, PLLCFGR, CFGR, AHB1ENR, AHB2ENR, AHB3ENR, RESERVED0,
        APB1ENR, APB2ENR, RESERVED1[2], AHB1LPENR, AHB2LPENR, AHB3LPENR,
        RESERVED2, APB1LPENR, APB2LPENR, RESERVED3[2], BDCR, CSR,
        RESERVED4[2], SSCTR, PLLI2SCFGR;
} RCC_TypeDef;

typedef struct {
    volatile uint32_t CR, CFR, CICR, CPR;
} IWDG_TypeDef;

typedef struct {
    volatile uint32_t CR1, CR2, SMCR, DIER, SR, EGR, CCMR1, CCMR2, CCER, CNT,
        PSC, ARR, RESERVED, CCR1, CCR2, CCR3, CCR4, RESERVED2, DCR, DMAR;
} TIM_TypeDef;

typedef struct {
    volatile uint32_t CTRL, LOAD, VAL, CALIB;
} SysTick_TypeDef;

typedef struct {
    volatile uint32_t MEMRMP, PMC, EXTICR[4], RESERVED[2];
} SYSCFG_TypeDef;

typedef struct {
    volatile uint32_t IMR, EMR, RTSR, FTSR, SWIER, PR;
} EXTI_TypeDef;

typedef struct {
    volatile uint32_t ACR, KEYR, OPTKEYR, SR, CR, AR, RESERVED, OBR, WRPR;
} FLASH_TypeDef;

#define PERIPH_BASE      0x40000000UL
#define APB1_BASE        (PERIPH_BASE)
#define APB2_BASE        (PERIPH_BASE + 0x00010000UL)
#define AHB1_BASE        (PERIPH_BASE + 0x00020000UL)

#define TIM2_BASE        (APB1_BASE + 0x0000)
#define TIM3_BASE        (APB1_BASE + 0x0400)
#define SPI2_BASE        (APB1_BASE + 0x3800)
#define SPI3_BASE        (APB1_BASE + 0x3C00)
#define USART2_BASE      (APB1_BASE + 0x4400)
#define IWDG_BASE        (APB1_BASE + 0x3000)
#define PWR_BASE         (APB1_BASE + 0x7000)

#define SPI1_BASE        (APB2_BASE + 0x3000)
#define USART1_BASE      (APB2_BASE + 0x1000)
#define ADC1_BASE        (APB2_BASE + 0x2000)
#define SDIO_BASE        (APB2_BASE + 0x2C00)

#define TIM1_BASE        (APB2_BASE + 0x0000)

#define TIM2             ((TIM_TypeDef*)TIM2_BASE)
#define TIM3             ((TIM_TypeDef*)TIM3_BASE)
#define SPI1             ((SPI_TypeDef*)SPI1_BASE)
#define SPI2             ((SPI_TypeDef*)SPI2_BASE)
#define SPI3             ((SPI_TypeDef*)SPI3_BASE)
#define USART1           ((USART_TypeDef*)USART1_BASE)
#define USART2           ((USART_TypeDef*)USART2_BASE)

#define GPIOA            ((GPIO_TypeDef*)(AHB1_BASE + 0x0000))
#define GPIOB            ((GPIO_TypeDef*)(AHB1_BASE + 0x0400))
#define GPIOC            ((GPIO_TypeDef*)(AHB1_BASE + 0x0800))
#define GPIOD            ((GPIO_TypeDef*)(AHB1_BASE + 0x0C00))
#define GPIOE            ((GPIO_TypeDef*)(AHB1_BASE + 0x1000))
#define GPIOH            ((GPIO_TypeDef*)(AHB1_BASE + 0x1C00))

#define RCC              ((RCC_TypeDef*)(AHB1_BASE + 0x3800))
#define FLASH_R          ((FLASH_TypeDef*)(AHB1_BASE + 0x3C00))

#define SYSCFG           ((SYSCFG_TypeDef*)(APB2_BASE + 0x3800))
#define EXTI             ((EXTI_TypeDef*)(APB2_BASE + 0x3C00))

#define SYSTICK          ((SysTick_TypeDef*)0xE000E010UL)
#define NVIC_ISER0       REG32(0xE000E100UL)
#define NVIC_ICER0       REG32(0xE000E180UL)
#define NVIC_ICPR0       REG32(0xE000E280UL)
#define NVIC_IPR         ((volatile uint8_t*)0xE000E400UL)
#define SCB_VTOR         REG32(0xE000ED08UL)
#define SCB_ICSR         REG32(0xE000ED04UL)
#define SCB_AIRCR        REG32(0xE000ED0CUL)

#define RCC_CR_HSION     (1UL << 0)
#define RCC_CR_HSIRDY    (1UL << 1)
#define RCC_CR_PLLON     (1UL << 24)
#define RCC_CR_PLLRDY    (1UL << 25)

#define RCC_CFGR_SW_HSI  0UL
#define RCC_CFGR_SW_PLL  (2UL << 0)
#define RCC_CFGR_SWS_PLL (2UL << 2)
#define RCC_CFGR_HPRE_DIV1  (0UL << 4)
#define RCC_CFGR_PPRE1_DIV2 (4UL << 10)
#define RCC_CFGR_PPRE2_DIV1 (0UL << 13)

#define RCC_PLLCFGR_PLLM(m)  ((m) << 0)
#define RCC_PLLCFGR_PLLN(n)  ((n) << 6)
#define RCC_PLLCFGR_PLLP(p)  (((p) / 2 - 1) << 16)
#define RCC_PLLCFGR_PLLSRC_HSI (0UL << 22)
#define RCC_PLLCFGR_PLLQ(q)  ((q) << 24)

#define RCC_AHB1ENR_GPIOAEN (1UL << 0)
#define RCC_AHB1ENR_GPIOBEN (1UL << 1)
#define RCC_AHB1ENR_GPIOCEN (1UL << 2)
#define RCC_AHB1ENR_DMA2EN  (1UL << 22)

#define RCC_APB1ENR_TIM3EN   (1UL << 1)
#define RCC_APB1ENR_SPI2EN   (1UL << 14)
#define RCC_APB1ENR_USART2EN (1UL << 17)

#define RCC_APB2ENR_TIM1EN   (1UL << 0)
#define RCC_APB2ENR_SPI1EN   (1UL << 12)
#define RCC_APB2ENR_SYSCFGEN (1UL << 14)

#define FLASH_ACR_LATENCY(n) ((n) << 0)
#define FLASH_ACR_PRFTEN  (1UL << 8)
#define FLASH_ACR_ICEN    (1UL << 9)
#define FLASH_ACR_DCEN    (1UL << 10)

#define GPIO_MODE_INPUT   0x0
#define GPIO_MODE_OUTPUT  0x1
#define GPIO_MODE_AF      0x2
#define GPIO_MODE_ANALOG  0x3
#define GPIO_OTYPE_PP     0x0
#define GPIO_OTYPE_OD     0x1
#define GPIO_PULL_NONE    0x0
#define GPIO_PULL_UP      0x1
#define GPIO_PULL_DOWN    0x2
#define GPIO_OSPEED_LOW   0x0
#define GPIO_OSPEED_MED   0x1
#define GPIO_OSPEED_HIGH  0x3

#define GPIO_AF0   0
#define GPIO_AF1   1
#define GPIO_AF5   5
#define GPIO_AF6   6
#define GPIO_AF7   7

static inline void gpio_mode(GPIO_TypeDef* p, unsigned pin, unsigned mode,
                             unsigned otype, unsigned ospeed, unsigned pull) {
    p->MODER = (p->MODER & ~(3UL << (pin * 2))) | ((uint32_t)mode << (pin * 2));
    p->OSPEEDR = (p->OSPEEDR & ~(3UL << (pin * 2))) | ((uint32_t)ospeed << (pin * 2));
    p->OTYPER = (p->OTYPER & ~(1UL << pin)) | ((uint32_t)otype << pin);
    p->PUPDR = (p->PUPDR & ~(3UL << (pin * 2))) | ((uint32_t)pull << (pin * 2));
}

static inline void gpio_af(GPIO_TypeDef* p, unsigned pin, unsigned af) {
    if (pin < 8) {
        p->AFRL = (p->AFRL & ~(0xFUL << (pin * 4))) | ((uint32_t)af << (pin * 4));
    } else {
        p->AFRH = (p->AFRH & ~(0xFUL << ((pin - 8) * 4))) | ((uint32_t)af << ((pin - 8) * 4));
    }
}

static inline void gpio_set(GPIO_TypeDef* p, unsigned pin) { p->BSRR = 1UL << pin; }
static inline void gpio_clear(GPIO_TypeDef* p, unsigned pin) { p->BSRR = 1UL << (pin + 16); }
static inline void gpio_write(GPIO_TypeDef* p, unsigned pin, int v) {
    p->BSRR = v ? (1UL << pin) : (1UL << (pin + 16));
}
static inline int gpio_read(GPIO_TypeDef* p, unsigned pin) {
    return (p->IDR >> pin) & 1UL;
}
static inline void gpio_toggle(GPIO_TypeDef* p, unsigned pin) { p->ODR ^= 1UL << pin; }

static inline void irq_enable(void)  { __asm volatile("cpsie i" ::: "memory"); }
static inline void irq_disable(void) { __asm volatile("cpsid i" ::: "memory"); }
static inline void dmb(void) { __asm volatile("dmb" ::: "memory"); }
static inline void dsb(void) { __asm volatile("dsb" ::: "memory"); }
static inline void isb(void) { __asm volatile("isb" ::: "memory"); }

static inline void nvic_enable_irq(unsigned irq) { NVIC_ISER0 = 1UL << irq; }

#endif
