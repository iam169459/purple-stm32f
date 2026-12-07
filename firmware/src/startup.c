#include <stdint.h>

extern uint32_t _estack, _sdata, _edata, _sidata, _sbss, _ebss;

int main(void);

void Reset_Handler(void);
void Default_Handler(void);
void NMI_Handler(void) __attribute__((weak, alias("Default_Handler"), noreturn));
void HardFault_Handler(void) __attribute__((weak, alias("Default_Handler"), noreturn));
void MemManage_Handler(void) __attribute__((weak, alias("Default_Handler"), noreturn));
void BusFault_Handler(void) __attribute__((weak, alias("Default_Handler"), noreturn));
void UsageFault_Handler(void) __attribute__((weak, alias("Default_Handler"), noreturn));
void SVC_Handler(void) __attribute__((weak, alias("Default_Handler"), noreturn));
void DebugMon_Handler(void) __attribute__((weak, alias("Default_Handler"), noreturn));
void PendSV_Handler(void) __attribute__((weak, alias("Default_Handler"), noreturn));
void SysTick_Handler(void) __attribute__((weak, alias("Default_Handler"), noreturn));

__attribute__((section(".isr_vector"), used))
void (*const g_vector_table[])(void) = {
    (void (*)(void))(&_estack),
    Reset_Handler,
    NMI_Handler,
    HardFault_Handler,
    MemManage_Handler,
    BusFault_Handler,
    UsageFault_Handler,
    0, 0, 0, 0,
    SVC_Handler,
    DebugMon_Handler,
    0,
    PendSV_Handler,
    SysTick_Handler,
    [16 ... 75] = Default_Handler,
};

__attribute__((noreturn)) void Reset_Handler(void) {
    uint32_t* src = &_sidata;
    for (uint32_t* dst = &_sdata; dst < &_edata;) *dst++ = *src++;
    for (uint32_t* dst = &_sbss; dst < &_ebss;) *dst++ = 0;
    main();
    for (;;) {}
}

__attribute__((noreturn)) void Default_Handler(void) {
    for (;;) {}
}
