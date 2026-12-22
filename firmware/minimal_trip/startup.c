/* Non-flashable bring-up image: no peripheral writes or CAN TX. */
#include <stdint.h>
extern uint32_t _stack, _sbss, _ebss, _sdata, _edata, _sidata;
void Reset_Handler(void);
static void halt(void) { for (;;) __asm volatile("wfi"); }
__attribute__((section(".vectors"),used))
const uintptr_t vectors[128] = {
    [0]=(uintptr_t)&_stack,
    [1]=(uintptr_t)Reset_Handler,
    [2 ... 127]=(uintptr_t)halt
};
void Reset_Handler(void)
{
    __asm volatile("cpsid i");
    *(volatile uint32_t *)0xe000ed08u=0x08002800u;
    __asm volatile("dsb\nisb" ::: "memory");
    for(uint32_t *p=&_sbss;p<&_ebss;) *p++=0;
    const uint32_t *src=&_sidata;
    for(uint32_t *p=&_sdata;p<&_edata;) *p++=*src++;
#ifdef MTF_INTEGRATED
    extern void mtf_main(void);
    mtf_main();
#endif
    halt();
}
