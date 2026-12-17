#ifndef N12_RECOVERY_H
#define N12_RECOVERY_H
#include "n12_qualified_keys.h"
#include "n12_stock_transport.h"
#include "bk_integrated.h"
#include "bk_body_sources.h"
/* Offline/injected-bus only. All _locked calls share one foreground owner
 * with CAN and UART producer/consumer IRQs masked; no ISR waits.
 * Caller supplies monotonic modulo-32-bit time and qualified ADC/base. */
enum {N12_REC_START=1,N12_REC_CAN=2,N12_REC_TX=4,N12_REC_LINK=8,N12_REC_INFO=16};
enum {N12_REC_BLOCKED=0,N12_REC_READY=1,N12_REC_PENDING=2};
typedef struct {
 N12QualifiedKeys model;
 BkState vehicle;
 BkBodySources body;
 N12StockTransport rx;
 N12StockBatch pending;
 uint32_t pending_since,max_wait,last_can,key_tick[3];
 unsigned can_dropped;
 uint8_t fault,last_valid,key_seen;
} N12Recovery;
static inline void n12_rec_flush_can_locked(N12Runtime *r){
 atomic_store_explicit(&r->can.tail,atomic_load_explicit(&r->can.head,memory_order_acquire),memory_order_release);
}
static inline void n12_rec_init_locked(N12Recovery *s,N12Runtime *r,uint8_t sources,uint32_t max_wait){
 *s=(N12Recovery){0};
 n12_qkeys_init(&s->model,sources);
 n12_stock_transport_gap_locked(&s->rx,r);
 n12_rec_flush_can_locked(r);
 s->can_dropped=atomic_load_explicit(&r->can_dropped,memory_order_relaxed);
 s->max_wait=max_wait;s->fault=N12_REC_START;
}
static inline void n12_rec_fault_locked(N12Recovery *s,N12Runtime *r,unsigned reason){
 /* Fault discards any retained batch; reuse its storage for model reset. */
 n12_qkeys_loss(&s->model,&s->pending);
 bk_reset(&s->vehicle);
 s->body=(BkBodySources){0};
 s->pending.count=0;s->pending.can3f0=0;s->last_valid=0;s->key_seen=0;
 s->fault|=(uint8_t)reason;
 n12_rec_flush_can_locked(r);
 s->can_dropped=atomic_load_explicit(&r->can_dropped,memory_order_relaxed);
 /* Published TX bytes may already be partially serialized; never truncate. */
}
static inline int n12_rec_rearm_locked(N12Recovery *s,N12Runtime *r,const N12Bus *bus,int boundary_confirmed,uint8_t a1){
 if(!s->fault||!boundary_confirmed||!s->max_wait||s->max_wait>UINT32_MAX/2u)return 0;
 if(atomic_load_explicit(&r->tx.head,memory_order_acquire)!=atomic_load_explicit(&r->tx.tail,memory_order_relaxed))return 0;
 /* Caller confirms host/link boundary and fresh A1, not merely empty ring.
  * Neutral UART level is a proposed resync policy, not stock startup. */
 if(s->model.keys.enabled){
  uint8_t zero=0;
  s->pending.count=0;s->pending.can3f0=0;
  n12_stock_message(&s->pending,0x12,&zero,1);
  int queued=n12_stock_batch_enqueue_locked(r,bus,2,0,&s->pending);
  s->pending.count=0;s->pending.can3f0=0;
  if(!queued)return 0;
 }
 n12_rec_flush_can_locked(r);
 n12_stock_transport_gap_locked(&s->rx,r);
 s->can_dropped=atomic_load_explicit(&r->can_dropped,memory_order_relaxed);
 s->last_valid=0;s->key_seen=0;s->fault=0;
 n12_qkeys_qualify(&s->model,a1);return 1;
}
/* Keep freshness invalidation independent of candidate output cadence.
 * All service calls must advance by at most half the timer range. */
#if !N12_CORE_ONLY
enum {N12_REC_CLOCK_MAX_AGE=60000};
#endif
static inline void n12_rec_expire(N12Recovery *s,uint32_t now){
 bk_age_expire(&s->vehicle.age,now);
 bk_body_expire(&s->body,now);
 n12_lcd_input_expire(&s->model.core.display.input,now);
#if !N12_CORE_ONLY
 if(s->model.clock.valid&&(uint32_t)(now-s->model.clock.tick)>N12_REC_CLOCK_MAX_AGE)
  s->model.clock.valid=0;
#endif
 /* No still-admissible queued record can precede this expired cursor. */
 if(s->last_valid&&(uint32_t)(now-s->last_can)>N12_LCD_MAX_AGE)s->last_valid=0;
 for(unsigned i=0;i<3;i++)
  if((s->key_seen&(1u<<i))&&(uint32_t)(now-s->key_tick[i])>UINT32_MAX/2u)
   s->key_seen&=(uint8_t)~(1u<<i);
#if !N12_CORE_ONLY
 if(s->model.gesture.held&&(uint32_t)(now-s->model.gesture.since)>UINT32_MAX/2u)
  n12_qkeys_gesture_cancel(&s->model);
#endif
}
/* Check discontinuity before retrying any pending batch. */
static inline int n12_rec_service_locked(N12Recovery *s,N12Runtime *r,const N12Bus *bus,uint32_t now){
 if(s->can_dropped!=atomic_load_explicit(&r->can_dropped,memory_order_relaxed))
  n12_rec_fault_locked(s,r,N12_REC_CAN);
 if(s->fault)return N12_REC_BLOCKED;
#if !N12_CORE_ONLY
 /* Check INFO deadline even with a retained UART batch or CAN backlog.
  * No candidate may be acknowledged after its allowed interval. */
 if(s->model.pulse_enabled&&n12_pulse_overdue(&s->model.pulse,now)){
  n12_pulse_expire(&s->model.pulse);
  n12_rec_fault_locked(s,r,N12_REC_INFO);return N12_REC_BLOCKED;
 }
#endif
 n12_rec_expire(s,now);
 if(!s->pending.count)return N12_REC_READY;
 if((uint32_t)(now-s->pending_since)>=s->max_wait){
  n12_rec_fault_locked(s,r,N12_REC_TX);return N12_REC_BLOCKED;
 }
 if(!n12_stock_batch_enqueue_locked(r,bus,2,0,&s->pending))return N12_REC_PENDING;
 s->pending.count=0;s->pending.can3f0=0;return N12_REC_READY;
}
/* Generate into retained storage only after service returned READY.
 * No new event may overwrite a blocked batch. On successful publication,
 * invalidate its count; on backpressure retain the exact bytes and time. */
static inline void n12_rec_publish_locked(N12Recovery *s,N12Runtime *r,const N12Bus *bus,uint32_t now){
 if(!s->pending.count){s->pending.can3f0=0;return;}
 if(!n12_stock_batch_enqueue_locked(r,bus,2,0,&s->pending)){
  s->pending_since=now;return;
 }
 s->pending.count=0;s->pending.can3f0=0;
}
/* Compatibility for external offline callers of the original submit helper. */
static inline void n12_rec_submit_locked(N12Recovery *s,N12Runtime *r,const N12Bus *bus,const N12StockBatch *b,uint32_t now){
 if(s->pending.count||s->fault||!b->count)return;
 s->pending=*b;
 n12_rec_publish_locked(s,r,bus,now);
}
/* Consume at most one CAN record. Return 1 if consumed, 0 otherwise. */
static inline int n12_rec_can_locked(N12Recovery *s,N12Runtime *r,const N12Bus *bus,uint32_t now){
 if(n12_rec_service_locked(s,r,bus,now)!=N12_REC_READY)return 0;
 const N12Sample *v=n12_can_peek(&r->can);
 if(!v)return 0;
 unsigned id=v->bytes[0]|((unsigned)v->bytes[1]<<8);
 if(id>0x7ff||v->bytes[2]||v->bytes[3]||v->bytes[8]||v->bytes[9]||v->bytes[10]>8||
    (uint32_t)(now-v->tick)>N12_LCD_MAX_AGE||
    (s->last_valid&&(uint32_t)(v->tick-s->last_can)>UINT32_MAX/2u)){
  n12_rec_fault_locked(s,r,N12_REC_CAN);return 1;
 }
 s->last_can=v->tick;s->last_valid=1;
 /* Observe the same validated record before releasing the ring slot. */
 bk_observe(&s->vehicle,v->bytes,20,v->tick);
 bk_body_observe(&s->body,id,v->bytes+11,v->bytes[10],v->tick);
 unsigned flags=n12_qkeys_rx(&s->model,(uint16_t)id,v->bytes+11,v->bytes[10],v->tick,now,&s->pending);
#if !N12_CORE_ONLY
 if(s->model.gesture_hold&&!n12_adapter_host_gate(&s->model.core))n12_qkeys_gesture_cancel(&s->model);
#endif
 if(id==0x470&&(flags&N12_STOCK_ACCEPTED)){s->key_tick[0]=v->tick;s->key_seen|=1u;}
 n12_can_consume(&r->can);
 n12_rec_publish_locked(s,r,bus,now);return 1;
}
static inline int n12_rec_adc_locked(N12Recovery *s,N12Runtime *r,const N12Bus *bus,unsigned selector,uint16_t sample,uint32_t now){
 if(n12_rec_service_locked(s,r,bus,now)!=N12_REC_READY)return 0;
 n12_qkeys_sample(&s->model,selector,sample,&s->pending);
#if !N12_CORE_ONLY
 if(selector==4&&sample<=4095u){
  N12GestureAction a=n12_qkeys_gesture_tick(&s->model,now);
  if(s->model.gesture_exclusive){
   if(a.action==N12_G_MEDIA){
    (void)n12_qkeys_gesture_take(&s->model);
    uint8_t zero=0;
    n12_stock_message(&s->pending,0x12,&a.raw,1);
    n12_stock_message(&s->pending,0x12,&zero,1);
   }else if(a.action==N12_G_NEXT&&s->model.pulse_enabled){
    (void)n12_qkeys_gesture_take(&s->model);
    (void)n12_pulse_level(&s->model.pulse,now);
    (void)n12_pulse_request(&s->model.pulse,now); /* busy requests discarded */
   }
  }
 }
#endif
 if(sample<=4095u&&(selector==4||selector==10)){unsigned i=selector==4?1:2;s->key_tick[i]=now;s->key_seen|=(uint8_t)(1u<<i);}
 n12_rec_publish_locked(s,r,bus,now);return 1;
}
#if !N12_CORE_ONLY
typedef struct {const N12Recovery *s;uint32_t now;} N12RecOverlay;
static inline unsigned n12_rec_local_overlay(N12LcdFrames *f,void *ctx){
 const N12RecOverlay *c=ctx;
 const N12Recovery *s=c->s;
 uint32_t now=c->now;
 if(!s->model.core.local_owner||!s->model.local.active||!n12_adapter_host_gate(&s->model.core))return 0;
 int numeric=!s->model.local.page.mode?
  n12_clock_render(f,&s->model.clock,now,N12_REC_CLOCK_MAX_AGE,(now/100u)%10u):
  n12_local_trip_render(f,&s->model.local.page,&s->vehicle,now,N12_LCD_MAX_AGE);
 return numeric?N12_LCD_LOCAL_NUMERIC:0;
}
#endif
/* Candidate CAN/SPI output only; no transmission. Suppress candidates when
 * their coupled UART batch is retained. Coalesced events are not replayed. */
static inline unsigned n12_rec_event_locked(N12Recovery *s,N12Runtime *r,const N12Bus *bus,const N12LcdFrames *base,const uint8_t aux[3],uint32_t now,int e10,int e50,unsigned events,N12LcdOutput *out){
 if(n12_rec_service_locked(s,r,bus,now)!=N12_REC_READY)return 0;
 if(!base){n12_rec_fault_locked(s,r,N12_REC_CAN);return 0;}
#if !N12_CORE_ONLY
 /* Timeout only while neutral; never synthesize a release from silence. */
 if(!s->model.keys.held[1])n12_qkeys_gesture_tick(&s->model,now);
 /* Apply local numeric bits to the existing composed snapshot. */
 N12RecOverlay ctx={s,now};
 unsigned mask=n12_qkeys_event_overlay(&s->model,base,aux,now,e10,e50,events,&s->pending,out,n12_rec_local_overlay,&ctx);
 if((mask&N12_LCD_EMIT_CAN)&&!(mask&N12_LCD_EMIT_SPI))out->layers&=~N12_LCD_LOCAL_NUMERIC;
#else
 unsigned mask=n12_qkeys_event(&s->model,base,aux,now,e10,e50,events,&s->pending,out);
#endif
 n12_rec_publish_locked(s,r,bus,now);
 if(s->pending.count)return 0;
#if !N12_CORE_ONLY
 if(s->model.pulse_enabled){
  if(!n12_adapter_host_gate(&s->model.core))n12_pulse_cancel(&s->model.pulse);
  else if((mask&N12_LCD_EMIT_CAN)&&out->can_id==0x28f){
   int high=n12_pulse_level(&s->model.pulse,now);
   out->can_data[4]=n12_stock_mask(out->can_data[4],8u,high?8u:0u);
   n12_pulse_ack(&s->model.pulse,now,high);
  }
 }
#endif
 return mask;
}
/* RX discontinuity is reported independently; caller decides if actual
 * host/link loss occurred and invokes fault(N12_REC_LINK) if so. */
static inline int n12_rec_rx_locked(N12Recovery *s,N12Runtime *r,unsigned budget,N12StockRequest *out){
 int result=n12_stock_transport_poll_locked(&s->rx,r,budget,out);
#if !N12_CORE_ONLY
 if(result==N12_RX_FRAME&&out->type==0x85&&s->model.core.local_owner&&n12_adapter_host_gate(&s->model.core))
  n12_clock_observe(&s->model.clock,out->data,out->length,atomic_load_explicit(&r->tick,memory_order_relaxed));
#endif
 return result;
}
#endif
