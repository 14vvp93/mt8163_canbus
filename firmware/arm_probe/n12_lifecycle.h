#ifndef N12_LIFECYCLE_H
#define N12_LIFECYCLE_H
#include "n12_recovery.h"
/* Injected bus only. Single foreground owner; all peripheral IRQs globally
 * masked during each call. Platform owns board qualification and isolation.
 * No model event may bypass the RUN gate. */
typedef enum {N12_LIFE_STOPPED,N12_LIFE_SYNC,N12_LIFE_RUN,N12_LIFE_DRAIN,N12_LIFE_FAULT} N12LifeState;
typedef struct {
 N12Recovery recovery;
 N12LifeState state;
 N12InitResult startup;
 uint8_t prepared;
} N12Lifecycle;
static inline void n12_life_init(N12Lifecycle *s){*s=(N12Lifecycle){0};}
/* Restart only after previous peripheral ownership ended and explicit host
 * boundary. Never reset queues while old UART bytes may still be shifting. */
static inline int n12_life_start_locked(N12Lifecycle *s,N12Runtime *r,N12CoreOps *o,const N12IrqOps *irq,unsigned budget,uint8_t sources,uint32_t max_wait,int boundary){
 if(s->state!=N12_LIFE_STOPPED||!boundary||!max_wait||max_wait>UINT32_MAX/2u||!n12_irq_valid(irq))return 0;
 s->startup=n12_core_start(r,o,irq,budget);
 if(s->startup!=N12_INIT_OK){s->state=N12_LIFE_FAULT;return 0;}
 s->prepared=1;
 n12_rec_init_locked(&s->recovery,r,sources,max_wait);
 s->state=N12_LIFE_SYNC;return 1;
}
static inline int n12_life_sync_locked(N12Lifecycle *s,N12Runtime *r,const N12Bus *b,int boundary,uint8_t a1){
 if(s->state!=N12_LIFE_SYNC||!boundary||!n12_uart_idle_locked(r,b))return 0;
 if(!n12_rec_rearm_locked(&s->recovery,r,b,1,a1))return 0;
 s->state=N12_LIFE_RUN;return 1;
}
static inline int n12_life_service_locked(N12Lifecycle *s,N12Runtime *r,const N12Bus *b,uint32_t now){
 if(s->state!=N12_LIFE_RUN)return N12_REC_BLOCKED;
 int result=n12_rec_service_locked(&s->recovery,r,b,now);
 if(result==N12_REC_BLOCKED)s->state=N12_LIFE_FAULT;
 return result;
}
/* Stop applying model events immediately, but allow published UART bytes
 * to drain via ISR. No new normal output, no truncation, no busy wait. */
static inline int n12_life_stop_locked(N12Lifecycle *s,N12Runtime *r){
 if(!s->prepared||s->state==N12_LIFE_DRAIN)return 0;
 n12_rec_fault_locked(&s->recovery,r,N12_REC_LINK);
 s->state=N12_LIFE_DRAIN;return 1;
}
static inline int n12_life_finish_locked(N12Lifecycle *s,N12Runtime *r,const N12Bus *b,const N12IrqOps *irq){
 if(s->state!=N12_LIFE_DRAIN||!n12_irq_valid(irq)||!n12_uart_idle_locked(r,b))return 0;
 n12_core_stop(b,irq);
 n12_rec_flush_can_locked(r);
 n12_stock_transport_gap_locked(&s->recovery.rx,r);
 s->prepared=0;s->state=N12_LIFE_STOPPED;return 1;
}
/* Failed partial startup: only an externally verified peripheral reset
 * and host boundary may clear the fault. No guessed cleanup MMIO. */
static inline int n12_life_reset_confirmed(N12Lifecycle *s,int confirmed){
 if(s->state!=N12_LIFE_FAULT||s->prepared||!confirmed)return 0;
 n12_life_init(s);return 1;
}
#endif
