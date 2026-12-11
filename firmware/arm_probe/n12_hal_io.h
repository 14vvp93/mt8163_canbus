#ifndef N12_HAL_IO_H
#define N12_HAL_IO_H
#include "n12_hal_plan.h"

/* Pure adapters for captured register values, not MMIO drivers. */
static inline int n12_can_record(uint32_t rir, uint32_t rdtr,
        uint32_t low, uint32_t high, uint8_t out[20]) {
    unsigned dlc=rdtr&15u;
    if ((rir&6u)||dlc>8) return 0; /* only standard data frames */
    for(unsigned i=0;i<20;i++) out[i]=0;
    unsigned id=rir>>21;
    out[0]=(uint8_t)id;out[1]=(uint8_t)(id>>8);
    out[10]=(uint8_t)dlc;
    for(unsigned i=0;i<dlc;i++)
        out[11+i]=(uint8_t)((i<4?low:high)>>((i&3u)*8u));
    out[19]=(uint8_t)(rdtr>>8);
    return 1;
}
static inline int n12_uart_rx(uint32_t status,uint32_t data,uint8_t *out) {
    /* Discard parity, framing, noise and overrun errors. */
    if (!(status&0x20u)||(status&15u)) return 0;
    *out=(uint8_t)data;
    return 1;
}
static inline int n12_uart_tx_ready(uint32_t status) {
    return !!(status&0x80u);
}
static inline uint32_t n12_tick(uint32_t now,uint32_t status) {
    return now+!!(status&1u);
}
#endif
