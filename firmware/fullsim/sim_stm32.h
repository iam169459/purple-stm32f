#ifndef SIM_STM32_H
#define SIM_STM32_H

#define STM32F411_H

#include <stdint.h>

typedef struct {
    volatile uint32_t MODER, OTYPER, OSPEEDR, PUPDR, IDR, ODR, BSRR, LCKR, AFRL, AFRH;
} GPIO_TypeDef;

typedef struct {
    volatile uint32_t CR, PLLCFGR, CFGR, AHB1ENR;
} RCC_TypeDef;

extern GPIO_TypeDef sim_gpio_a;
extern GPIO_TypeDef sim_gpio_b;
extern GPIO_TypeDef sim_gpio_c;
extern RCC_TypeDef sim_rcc;

#define GPIOA (&sim_gpio_a)
#define GPIOB (&sim_gpio_b)
#define GPIOC (&sim_gpio_c)
#define RCC (&sim_rcc)

#define RCC_AHB1ENR_GPIOAEN (1UL << 0)
#define RCC_AHB1ENR_GPIOBEN (1UL << 1)
#define RCC_AHB1ENR_GPIOCEN (1UL << 2)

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

#define GPIO_AF0 0
#define GPIO_AF1 1
#define GPIO_AF5 5
#define GPIO_AF6 6
#define GPIO_AF7 7

void sim_gpio_mode(GPIO_TypeDef* p, unsigned pin, unsigned mode,
                   unsigned otype, unsigned ospeed, unsigned pull);
void sim_gpio_af(GPIO_TypeDef* p, unsigned pin, unsigned af);
void sim_gpio_write(GPIO_TypeDef* p, unsigned pin, int v);
int sim_gpio_read(GPIO_TypeDef* p, unsigned pin);

static inline void gpio_mode(GPIO_TypeDef* p, unsigned pin, unsigned mode,
                             unsigned otype, unsigned ospeed, unsigned pull) {
    sim_gpio_mode(p, pin, mode, otype, ospeed, pull);
}

static inline void gpio_af(GPIO_TypeDef* p, unsigned pin, unsigned af) {
    sim_gpio_af(p, pin, af);
}

static inline void gpio_set(GPIO_TypeDef* p, unsigned pin) { sim_gpio_write(p, pin, 1); }
static inline void gpio_clear(GPIO_TypeDef* p, unsigned pin) { sim_gpio_write(p, pin, 0); }
static inline void gpio_write(GPIO_TypeDef* p, unsigned pin, int v) { sim_gpio_write(p, pin, v); }
static inline int gpio_read(GPIO_TypeDef* p, unsigned pin) { return sim_gpio_read(p, pin); }
static inline void gpio_toggle(GPIO_TypeDef* p, unsigned pin) {
    sim_gpio_write(p, pin, !sim_gpio_read(p, pin));
}

static inline void irq_enable(void) {}
static inline void irq_disable(void) {}
static inline void dmb(void) {}
static inline void dsb(void) {}
static inline void isb(void) {}

#endif
