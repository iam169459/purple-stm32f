typedef volatile unsigned int vu32;
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;

#define RCC_BASE     0x40023800u
#define AHB1ENR     (*(vu32*)(RCC_BASE + 0x30))
#define GPIOA       0x40020000u
#define GPIOB       0x40020400u
#define GPIOC       0x40020800u
#define MODER(p)    (*(vu32*)((p) + 0x00))
#define OTYPER(p)   (*(vu32*)((p) + 0x04))
#define OSPEEDR(p)  (*(vu32*)((p) + 0x08))
#define PUPDR(p)    (*(vu32*)((p) + 0x0C))
#define ODR(p)      (*(vu32*)((p) + 0x14))
#define BSRR(p)     (*(vu32*)((p) + 0x18))
#define AFRL(p)     (*(vu32*)((p) + 0x20))
#define SPI1_BASE   0x40013000u
#define SPI_CR1     (*(vu32*)(SPI1_BASE + 0x00))
#define SPI_SR      (*(vu32*)(SPI1_BASE + 0x08))
#define SPI_DR      (*(vu32*)(SPI1_BASE + 0x0C))
#define APB2ENR     (*(vu32*)(RCC_BASE + 0x44))

#define PIN_OUT(p, n)  do { MODER(p) &= ~(3u << (2 * (n))); MODER(p) |= (1u << (2 * (n))); \
                            OTYPER(p) &= ~(1u << (n)); OSPEEDR(p) &= ~(3u << (2 * (n))); } while (0)
#define PIN_AF(p, n, af) do { MODER(p) &= ~(3u << (2 * (n))); MODER(p) |= (2u << (2 * (n))); \
                              OSPEEDR(p) |= (3u << (2 * (n))); \
                              if ((n) < 8) { AFRL(p) &= ~(15u << (4 * (n))); AFRL(p) |= ((af) << (4 * (n))); } } while (0)
#define HI(p, n)  (BSRR(p) = (1u << (n)))
#define LO(p, n)  (BSRR(p) = (1u << ((n) + 16)))

#define CS_H  HI(GPIOA, 4)
#define CS_L  LO(GPIOA, 4)
#define DC_H  HI(GPIOB, 1)
#define DC_L  LO(GPIOB, 1)
#define RST_H HI(GPIOB, 0)
#define RST_L LO(GPIOB, 0)
#define BL_H  HI(GPIOB, 2)

extern u32 _sidata, _sdata, _edata, _sbss, _ebss, _estack;

static void spin(vu32 n) { while (n--) {} }
static void delay(u32 ms) { while (ms--) spin(3000); }

static void spi_byte(u8 b) {
    while (!(SPI_SR & 2u)) {}
    SPI_DR = b;
    while (SPI_SR & 0x80u) {}
}

static void cmd(u8 c) { DC_L; CS_L; spi_byte(c); CS_H; DC_H; }
static void arg(u8 a) { CS_L; spi_byte(a); CS_H; }

static void fill(u16 color) {
    u32 i;
    u8 hi = (u8)(color >> 8), lo = (u8)color;
    cmd(0x2C);
    CS_L; DC_H;
    for (i = 0; i < 160u * 128u; i++) {
        spi_byte(hi);
        spi_byte(lo);
    }
    CS_H;
}

static void led(int on) { if (on) LO(GPIOC, 13); else HI(GPIOC, 13); }

static void lcd_init(void) {
    PIN_OUT(GPIOA, 4);
    PIN_OUT(GPIOB, 0);
    PIN_OUT(GPIOB, 1);
    PIN_OUT(GPIOB, 2);
    PIN_AF(GPIOA, 5, 5);
    PIN_AF(GPIOA, 7, 5);
    CS_H; DC_H; RST_H; BL_H;
    APB2ENR |= (1u << 12);
    spin(100);
    SPI_CR1 = 0;
    SPI_CR1 = (1u << 9) | (1u << 8) | (1u << 2) | (2u << 3) | (1u << 6);
    RST_L; delay(10); RST_H; delay(150);
    cmd(0x01); delay(150);
    cmd(0x11); delay(120);
    cmd(0x3A); arg(0x05); delay(10);
    cmd(0x36); arg(0x00);
    cmd(0x2A); arg(0x00); arg(0x00); arg(0x00); arg(0x7F);
    cmd(0x2B); arg(0x00); arg(0x00); arg(0x00); arg(0x9F);
    cmd(0x21);
    cmd(0x13); delay(10);
    cmd(0x29); delay(100);
}

int main(void) {
    int i;
    AHB1ENR |= (1u | 2u | 4u);
    spin(100);
    (void)AHB1ENR;
    PIN_OUT(GPIOC, 13);
    for (i = 0; i < 3; i++) {
        led(1); delay(120); led(0); delay(120);
    }
    lcd_init();
    for (;;) {
        fill(0xF800); led(1); delay(600);
        fill(0x07E0); led(0); delay(600);
        fill(0x001F); led(1); delay(600);
        fill(0xFFFF); led(0); delay(600);
    }
}

void Reset_Handler(void) {
    u32 *src = &_sidata, *dst = &_sdata;
    while (dst < &_edata) *dst++ = *src++;
    dst = &_sbss;
    while (dst < &_ebss) *dst++ = 0;
    main();
    for (;;) {}
}

static void Default_Handler(void) { for (;;) {} }

__attribute__((section(".isr_vector"), used))
static void (* const vectors[])(void) = {
    (void (*)(void))(&_estack),
    Reset_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler
};
