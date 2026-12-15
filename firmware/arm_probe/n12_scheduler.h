#ifndef N12_SCHEDULER_H
#define N12_SCHEDULER_H
#include "n12_lifecycle.h"
/* Offline scheduler, stock transport only. One foreground owner with
 * peripheral IRQs masked for each bounded call. No physical CAN/SPI TX.
 * Periodic stock flags and ADC samples are supplied by qualified acquisition;
 * their cadence is not inferred here. */
enum {N12_SCHED_CAN_BUDGET=4,N12_SCHED_UART_BUDGET=16};
typedef struct {
 uint32_t last10,last50,session,last_step;
 uint32_t adc_tick,wait_since;
 uint8_t armed,adc_done,waiting;
} N12Scheduler;
typedef struct {
 const N12LcdFrames *base;
 const uint8_t *aux;
 unsigned events;
 uint16_t adc4,adc10;
 uint8_t adc_mask;
 uint32_t base_tick,adc_tick;
 uint32_t key_timeout;
 uint32_t event_timeout; /* zero disables starvation fault */
} N12SchedulerInput;
typedef struct {
 N12LcdOutput lcd;
 N12StockRequest request;
 unsigned lcd_mask,can_count,adc_count;
 int rx_result;
} N12SchedulerOutput;
static inline void n12_sched_init(N12Scheduler *s){*s=(N12Scheduler){0};}
/* Collect simultaneous discontinuities before any operation can reset
 * the recorded counters. Caller owns the same critical section. */
static inline unsigned n12_sched_loss(const N12Lifecycle *l,const N12Runtime *r){
 unsigned fault=0;
 if(l->recovery.can_dropped!=atomic_load_explicit(&r->can_dropped,memory_order_relaxed))fault|=N12_REC_CAN;
 if(l->recovery.rx.errors!=atomic_load_explicit(&r->uart_errors,memory_order_relaxed)||
    l->recovery.rx.dropped!=atomic_load_explicit(&r->uart_dropped,memory_order_relaxed))fault|=N12_REC_LINK;
 return fault;
}
static inline int n12_sched_ready(N12Lifecycle *l,N12Runtime *r,const N12Bus *b,uint32_t now){
 if(l->state!=N12_LIFE_RUN)return 0;
 unsigned fault=n12_sched_loss(l,r);
 if(fault){n12_rec_fault_locked(&l->recovery,r,fault);n12_life_after(l);return 0;}
 return n12_life_service_locked(l,r,b,now)==N12_REC_READY;
}
static inline void n12_sched_step_locked(N12Scheduler *s,N12Lifecycle *l,N12Runtime *r,const N12Bus *b,const N12SchedulerInput *in,N12SchedulerOutput *out){
 *out=(N12SchedulerOutput){0};
 if(l->state!=N12_LIFE_RUN){s->armed=0;return;}
 uint32_t now=atomic_load_explicit(&r->tick,memory_order_relaxed);
 if(!s->armed||s->session!=l->session){
  s->last10=s->last50=s->last_step=now;s->session=l->session;s->armed=1;s->adc_done=0;s->waiting=0;s->adc_tick=now;
 }
 unsigned fault=n12_sched_loss(l,r);
 if((uint32_t)(now-s->last_step)>UINT32_MAX/2u)fault|=N12_REC_CAN;
 s->last_step=now;
 int e10=(uint32_t)(now-s->last10)>=10u,e50=(uint32_t)(now-s->last50)>=50u;
 /* Coalesce missed periods, even under backpressure; no replay burst. */
 if(e10)s->last10=now;
 if(e50)s->last50=now;
 /* Optional explicitly configured source-silence policy. A held key
  * with expired evidence faults before retry, rather than publishing a
  * potentially stale press. Zero disables until cadence is qualified. */
 if(in&&in->key_timeout&&in->key_timeout<=UINT32_MAX/2u){
  for(unsigned i=0;i<3;i++)if(l->recovery.model.keys.held[i]&&
    (!(l->recovery.key_seen&(1u<<i))||(uint32_t)(now-l->recovery.key_tick[i])>=in->key_timeout)){
   fault|=N12_REC_CAN;
  }
 }
 /* Invalid base must win over retrying an older pending batch. */
 if(!in||!in->base||(uint32_t)(now-in->base_tick)>N12_LCD_MAX_AGE)fault|=N12_REC_CAN;
 if(in&&(in->key_timeout>UINT32_MAX/2u||in->event_timeout>UINT32_MAX/2u))fault|=N12_REC_CAN;
 if(in&&in->event_timeout&&s->waiting&&
    (uint32_t)(now-s->wait_since)>=in->event_timeout)fault|=N12_REC_CAN;
 if(fault){n12_rec_fault_locked(&l->recovery,r,fault);n12_life_after(l);return;}
 int ready=n12_life_service_locked(l,r,b,now);
 if(ready==N12_REC_BLOCKED)return;
 if(ready==N12_REC_READY){
  for(unsigned i=0;i<N12_SCHED_CAN_BUDGET;i++){
   if(!n12_life_can_locked(l,r,b,now))break;
   out->can_count++;
   if(l->state!=N12_LIFE_RUN)return;
   if(l->recovery.pending.count)break;
  }
 }
 /* Parse while TX is blocked; only the opt-in local clock route observes
  * a completed UART85 request. Preserve ordered CAN/model processing. */
 out->rx_result=n12_life_rx_locked(l,r,b,now,N12_SCHED_UART_BUDGET,&out->request);
 if(l->state!=N12_LIFE_RUN)return;
 if(l->recovery.pending.count||n12_can_peek(&r->can)){
  if(!s->waiting){s->waiting=1;s->wait_since=now;}
  return;
 }
 /* At most one acquisition per channel per tick, including repeated
  * foreground calls. Different channels may arrive in separate calls. */
 if(s->adc_tick!=now){s->adc_tick=now;s->adc_done=0;}
 unsigned adc_mask=in->adc_tick==now?(in->adc_mask&~s->adc_done):0;
 if(adc_mask&1u){
  unsigned consumed=(unsigned)n12_life_adc_locked(l,r,b,4,in->adc4,now);
  out->adc_count+=consumed;
  if(consumed)s->adc_done|=1u;
  if(l->state!=N12_LIFE_RUN||l->recovery.pending.count){
   if(!s->waiting){s->waiting=1;s->wait_since=now;}
   return;
  }
 }
 if(adc_mask&2u){
  unsigned consumed=(unsigned)n12_life_adc_locked(l,r,b,10,in->adc10,now);
  out->adc_count+=consumed;
  if(consumed)s->adc_done|=2u;
  if(l->state!=N12_LIFE_RUN||l->recovery.pending.count){
   if(!s->waiting){s->waiting=1;s->wait_since=now;}
   return;
  }
 }
 s->waiting=0;
 out->lcd_mask=n12_life_event_locked(l,r,b,in->base,in->aux,now,e10,e50,in->events,&out->lcd);
}
#endif
