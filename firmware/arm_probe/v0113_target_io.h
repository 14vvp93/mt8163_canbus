#ifndef V0113_TARGET_IO_H
#define V0113_TARGET_IO_H
#include <stdint.h>
/* Host substitution only; no extra target storage or indirect dispatch. */
#ifdef N12_TARGET_TEST
void *n12_target_test_ram(uintptr_t address);
void n12_target_test_stock(uint8_t raw,uint8_t marker);
int n12_target_test_send(uint8_t cmd,const uint8_t *data,unsigned n);
int n12_target_test_can(const uint8_t *record);
#define N12_RAM(type,addr) ((volatile type *)n12_target_test_ram(addr))
#define N12_STOCK_KEY n12_target_test_stock
#define N12_STOCK_SEND n12_target_test_send
#define N12_STOCK_CAN n12_target_test_can
#else
#define N12_RAM(type,addr) ((volatile type *)(uintptr_t)(addr))
#define N12_STOCK_KEY ((void (*)(uint8_t,uint8_t))0x08006f35u)
#define N12_STOCK_SEND ((int (*)(uint8_t,const uint8_t *,unsigned))0x0800357du)
#define N12_STOCK_CAN ((int (*)(const uint8_t *))0x08004bddu)
#endif
#endif
