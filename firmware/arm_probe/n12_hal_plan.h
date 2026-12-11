#ifndef N12_HAL_PLAN_H
#define N12_HAL_PLAN_H
#include <stdint.h>

/* Pure register calculations; no MMIO, no hardware writes. */
enum {
    N12_HSE_HZ = 24000000, N12_HCLK_HZ = 36000000,
    N12_PCLK1_HZ = 18000000, N12_PCLK2_HZ = 36000000,
    N12_TIMER_HZ = 36000000,
    N12_CAN_BTR = 0x003c0007, N12_UART_BRR = 1875,
    N12_TIM_PSC = 359, N12_TIM_ARR = 99
};
typedef struct {
    uint32_t mode, pull, af_low, af_high, type, drive, slew;
} N12GpioPlan;

static inline uint32_t n12_field(uint32_t old, unsigned shift,
                                 uint32_t mask, uint32_t value) {
    return (old & ~(mask << shift)) | ((value & mask) << shift);
}
static inline void n12_pin(N12GpioPlan *p, unsigned pin,
                           unsigned mode, unsigned pull, unsigned af) {
    if (pin >= 16) return;
    if (mode == 0 || mode == 2 || mode == 3) {
        uint32_t *r = pin < 8 ? &p->af_low : &p->af_high;
        *r = n12_field(*r, (pin & 7u)*4u, 15u, af);
    }
    p->mode = n12_field(p->mode, pin*2u, 3u, mode);
    p->pull = n12_field(p->pull, pin*2u, 3u, pull);
    if (mode == 1 || mode == 2) {
        p->type = n12_field(p->type, pin, 1u, 0);
        p->drive = n12_field(p->drive, pin*2u, 3u, 0);
        p->slew = n12_field(p->slew, pin, 1u, 0);
    }
}
static inline void n12_core_pins(N12GpioPlan *a) {
    n12_pin(a, 9, 2, 0, 4);
    n12_pin(a, 10, 2, 1, 4);
    n12_pin(a, 11, 0, 1, 1);
    n12_pin(a, 12, 2, 1, 1);
}
/* SILM added for bench passive capture only; not stock BTR. */
static inline uint32_t n12_can_timing(unsigned silent) {
    return N12_CAN_BTR | (silent ? (1u << 31) : 0u);
}
#endif
