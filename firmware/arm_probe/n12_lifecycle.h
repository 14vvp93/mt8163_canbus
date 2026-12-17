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
 uint8_t prepared,stop_faults;
 uint32_t drain_since,session;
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
 s->session++;s->state=N12_LIFE_RUN;return 1;
}
/* Collect both counters before any reset, shared by every RUN entry.
 * UART gaps invalidate the parser and buffered RX; published TX survives. */
static inline unsigned n12_life_loss(const N12Lifecycle *s,const N12Runtime *r){
 unsigned fault=0;
 if(s->recovery.can_dropped!=atomic_load_explicit(&r->can_dropped,memory_order_relaxed))fault|=N12_REC_CAN;
 if(s->recovery.rx.errors!=atomic_load_explicit(&r->uart_errors,memory_order_relaxed)||
    s->recovery.rx.dropped!=atomic_load_explicit(&r->uart_dropped,memory_order_relaxed))fault|=N12_REC_LINK;
 return fault;
}
static inline void n12_life_fault_locked(N12Lifecycle *s,N12Runtime *r,unsigned fault){
 n12_rec_fault_locked(&s->recovery,r,fault);
 if(fault&N12_REC_LINK)n12_stock_transport_gap_locked(&s->recovery.rx,r);
 s->state=N12_LIFE_FAULT;
}
/* Only called in RUN. Extra caller qualification failures are combined
 * with transport discontinuities before retrying retained output. */
static inline unsigned n12_life_preflight_locked(N12Lifecycle *s,N12Runtime *r,unsigned extra){
 unsigned fault=n12_life_loss(s,r)|extra;
 if(fault)n12_life_fault_locked(s,r,fault);
 return fault;
}
static inline int n12_life_service_locked(N12Lifecycle *s,N12Runtime *r,const N12Bus *b,uint32_t now){
 if(s->state!=N12_LIFE_RUN||n12_life_preflight_locked(s,r,0))return N12_REC_BLOCKED;
 int result=n12_rec_service_locked(&s->recovery,r,b,now);
 if(result==N12_REC_BLOCKED)s->state=N12_LIFE_FAULT;
 return result;
}
/* Read-only snapshot; do not retry TX or expose known discontinuities.
 * Caller masks IRQs, uses runtime time and consumes fresh mask. */
static inline int n12_life_vehicle_locked(const N12Lifecycle *s,const N12Runtime *r,const uint32_t limits[9],BkSnapshot *out){
 if(!s||!r||s->state!=N12_LIFE_RUN||s->recovery.fault||
    n12_life_loss(s,r))return 0;
 return bk_snapshot(&s->recovery.vehicle,atomic_load_explicit(&r->tick,memory_order_relaxed),limits,out);
}
/* Independent source evidence, with a separate age for 43E. Does not
 * modify the original UART40 last-writer behavior or the nine-slot snapshot. */
static inline int n12_life_body_locked(const N12Lifecycle *s,const N12Runtime *r,uint32_t limit433,uint32_t limit43e,BkBodyEvidence *out){
 if(!s||!r||s->state!=N12_LIFE_RUN||s->recovery.fault||n12_life_loss(s,r))return 0;
 return bk_body_evidence(&s->recovery.body,atomic_load_explicit(&r->tick,memory_order_relaxed),limit433,limit43e,out);
}
/* All public lifecycle event paths enforce state before touching the model.
 * Recovery operations may discover a new fault during the event itself. */
static inline void n12_life_after(N12Lifecycle *s){
 if(s->recovery.fault)s->state=N12_LIFE_FAULT;
}
static inline int n12_life_can_locked(N12Lifecycle *s,N12Runtime *r,const N12Bus *b,uint32_t now){
 if(s->state!=N12_LIFE_RUN||n12_life_preflight_locked(s,r,0))return 0;
 int result=n12_rec_can_locked(&s->recovery,r,b,now);
 n12_life_after(s);return result;
}
static inline int n12_life_adc_locked(N12Lifecycle *s,N12Runtime *r,const N12Bus *b,unsigned selector,uint16_t sample,uint32_t now){
 if(s->state!=N12_LIFE_RUN||n12_life_preflight_locked(s,r,0))return 0;
 int result=n12_rec_adc_locked(&s->recovery,r,b,selector,sample,now);
 n12_life_after(s);return result;
}
static inline unsigned n12_life_event_locked(N12Lifecycle *s,N12Runtime *r,const N12Bus *b,const N12LcdFrames *base,const uint8_t aux[3],uint32_t now,int e10,int e50,unsigned events,N12LcdOutput *out){
 if(s->state!=N12_LIFE_RUN||n12_life_preflight_locked(s,r,base?0:N12_REC_CAN))return 0;
 unsigned result=n12_rec_event_locked(&s->recovery,r,b,base,aux,now,e10,e50,events,out);
 n12_life_after(s);return result;
}
/* RX is parsed only, never dispatched. Treat a known UART discontinuity
 * as a link fault in this stricter lifecycle policy. */
static inline int n12_life_rx_locked(N12Lifecycle *s,N12Runtime *r,const N12Bus *b,uint32_t now,unsigned budget,N12StockRequest *out){
 if(s->state!=N12_LIFE_RUN)return N12_RX_MORE;
 unsigned fault=n12_life_preflight_locked(s,r,0);
 if(fault)return (fault&N12_REC_LINK)?N12_RX_GAP:N12_RX_MORE;
 int ready=n12_rec_service_locked(&s->recovery,r,b,now);
 n12_life_after(s);
 if(ready==N12_REC_BLOCKED)return N12_RX_MORE;
 int result=n12_rec_rx_locked(&s->recovery,r,budget,out);
 if(result==N12_RX_GAP)n12_life_fault_locked(s,r,N12_REC_LINK);
 return result;
}
/* Stop applying model events immediately, but allow published UART bytes
 * to drain via ISR. No new normal output, no truncation, no busy wait. */
static inline int n12_life_stop_locked(N12Lifecycle *s,N12Runtime *r){
 if(!s->prepared||s->state==N12_LIFE_DRAIN)return 0;
 n12_rec_fault_locked(&s->recovery,r,N12_REC_LINK);
 s->drain_since=atomic_load_explicit(&r->tick,memory_order_relaxed);
 s->state=N12_LIFE_DRAIN;return 1;
}
static inline int n12_life_finish_locked(N12Lifecycle *s,N12Runtime *r,const N12Bus *b,const N12IrqOps *irq){
 if(s->state!=N12_LIFE_DRAIN||!n12_irq_valid(irq)||!n12_uart_idle_locked(r,b))return 0;
 n12_core_stop(b,irq);
 s->stop_faults=(uint8_t)n12_core_stop_faults(b);
 /* IRQ mask callbacks have no readback contract. Even on a failed
  * disable, never resume model processing or attempt UART drain again.
  * External reset/isolation qualification is mandatory. */
 if(s->stop_faults){
  s->prepared=0;s->state=N12_LIFE_FAULT;return 0;
 }
 n12_rec_flush_can_locked(r);
 n12_stock_transport_gap_locked(&s->recovery.rx,r);
 s->prepared=0;s->state=N12_LIFE_STOPPED;return 1;
}
/* Timeout is diagnostic only. Continue allowing UART drain; never reset
 * a potentially partial frame. Deadline uses the runtime tick domain. */
enum {N12_DRAIN_INACTIVE,N12_DRAIN_WAIT,N12_DRAIN_IDLE,N12_DRAIN_EXPIRED};
static inline int n12_life_drain_locked(const N12Lifecycle *s,const N12Runtime *r,const N12Bus *b){
 if(s->state!=N12_LIFE_DRAIN)return N12_DRAIN_INACTIVE;
 if(n12_uart_idle_locked(r,b))return N12_DRAIN_IDLE;
 uint32_t now=atomic_load_explicit(&r->tick,memory_order_relaxed);
 return (uint32_t)(now-s->drain_since)>=s->recovery.max_wait?N12_DRAIN_EXPIRED:N12_DRAIN_WAIT;
}
/* Failed partial startup or stop: only an externally verified peripheral reset
 * and host boundary may clear the fault. No guessed cleanup MMIO. */
static inline int n12_life_reset_confirmed(N12Lifecycle *s,int confirmed){
 if(s->state!=N12_LIFE_FAULT||s->prepared||!confirmed)return 0;
 uint32_t session=s->session;
 n12_life_init(s);s->session=session;return 1;
}
#endif
