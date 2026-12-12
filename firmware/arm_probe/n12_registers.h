#ifndef N12_REGISTERS_H
#define N12_REGISTERS_H
#include "n12_runtime.h"
/* Candidate N32 register operations. Injected bus only.
 * Caller owns clock/reset, isolation and critical sections. */
static inline void n12_reg_can_request(const N12Bus *b,int enter){
 uintptr_t a=N12_CAN_BASE;
 uint32_t v=b->read(b->ctx,a);
 b->write(b->ctx,a,(v&~3u)|(enter?1u:0u));
}
static inline int n12_reg_can_ack(const N12Bus *b){
 unsigned v=b->read(b->ctx,N12_CAN_BASE+4)&3u;
 return v==0?0:v==1?1:-1;
}
static inline int n12_reg_can_silent(const N12Bus *b,uint32_t timing){
 if(n12_reg_can_ack(b)!=1||timing!=0x803c0007u)return 0;
 b->write(b->ctx,N12_CAN_BASE+0x1c,timing);
 return b->read(b->ctx,N12_CAN_BASE+0x1c)==timing;
}
static inline void n12_reg_uart_txe(const N12Bus *b,int enable){
 uintptr_t a=N12_UART_BASE+0xc;
 uint32_t v=b->read(b->ctx,a);
 b->write(b->ctx,a,enable?v|128u:v&~128u);
}
/* Filter bank zero, standard data frames only (IDE/RTR mask).
 * Requires reset-owned CAN peripheral and confirmed init state. */
static inline void n12_reg_bits(const N12Bus *b,uintptr_t a,uint32_t clear,uint32_t set){
 b->write(b->ctx,a,(b->read(b->ctx,a)&~clear)|set);
}
static inline int n12_reg_can_filter(const N12Bus *b){
 uintptr_t a=N12_CAN_BASE;
 if(n12_reg_can_ack(b)!=1)return 0;
 n12_reg_bits(b,a+0x200,0,1);
 b->write(b->ctx,a+0x21c,0);
 n12_reg_bits(b,a+0x20c,0,1);
 n12_reg_bits(b,a+0x204,1,0);
 n12_reg_bits(b,a+0x214,1,0);
 b->write(b->ctx,a+0x240,0);
 b->write(b->ctx,a+0x244,6);
 b->write(b->ctx,a+0x21c,1);
 n12_reg_bits(b,a+0x200,1,0);
 return !(b->read(b->ctx,a+0x200)&1u)&&
  b->read(b->ctx,a+0x21c)==1u&&
  (b->read(b->ctx,a+0x20c)&1u)&&
  !(b->read(b->ctx,a+0x204)&1u)&&
  !(b->read(b->ctx,a+0x214)&1u)&&
  b->read(b->ctx,a+0x240)==0u&&b->read(b->ctx,a+0x244)==6u;
}
/* Reset-owned peripherals; clocks qualified, NVIC masked.
 * Configure only; activation is a separate step. */
static inline void n12_reg_uart_prepare(const N12Bus *b){
 uintptr_t a=N12_UART_BASE;
 b->write(b->ctx,a+0xc,0);
 b->write(b->ctx,a+0x10,0);
 b->write(b->ctx,a+0x14,0);
 b->write(b->ctx,a+8,1875);
}
static inline void n12_reg_timer_prepare(const N12Bus *b){
 uintptr_t a=N12_TIM_BASE;
 b->write(b->ctx,a,0);
 b->write(b->ctx,a+0xc,0);
 b->write(b->ctx,a+0x28,359);
 b->write(b->ctx,a+0x2c,99);
 b->write(b->ctx,a+0x14,1);
 b->write(b->ctx,a+0x10,~UINT32_C(1));
}
/* Candidate configuration readback, not proof of electrical isolation.
 * Check only stable programmed fields; do not read UART data or FIFO. */
static inline int n12_reg_prepared(const N12Bus *b){
 return b->read(b->ctx,N12_CAN_BASE+0x1c)==n12_can_timing(1)&&
  n12_reg_can_ack(b)==0&&
  b->read(b->ctx,N12_UART_BASE+8)==N12_UART_BRR&&
  b->read(b->ctx,N12_UART_BASE+0xc)==0u&&
  b->read(b->ctx,N12_UART_BASE+0x10)==0u&&
  b->read(b->ctx,N12_UART_BASE+0x14)==0u&&
  b->read(b->ctx,N12_TIM_BASE)==0u&&
  b->read(b->ctx,N12_TIM_BASE+0xc)==0u&&
  b->read(b->ctx,N12_TIM_BASE+0x28)==N12_TIM_PSC&&
  b->read(b->ctx,N12_TIM_BASE+0x2c)==N12_TIM_ARR;
}
#endif
