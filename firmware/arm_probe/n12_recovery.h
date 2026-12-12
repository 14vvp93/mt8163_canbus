#ifndef N12_RECOVERY_H
#define N12_RECOVERY_H
#include "n12_qualified_keys.h"
#include "n12_stock_transport.h"
/* Offline/injected-bus only. All _locked calls share one foreground owner
 * with CAN and UART producer/consumer IRQs masked; no ISR waits.
 * Caller supplies monotonic modulo-32-bit time and qualified ADC/base. */
enum {N12_REC_START=1,N12_REC_CAN=2,N12_REC_TX=4,N12_REC_LINK=8};
enum {N12_REC_BLOCKED=0,N12_REC_READY=1,N12_REC_PENDING=2};
typedef struct {
 N12QualifiedKeys model;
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
 N12StockBatch discard;
 n12_qkeys_loss(&s->model,&discard);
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
  N12StockBatch b={0};uint8_t zero=0;
  n12_stock_message(&b,0x12,&zero,1);
  if(!n12_stock_batch_enqueue_locked(r,bus,2,0,&b))return 0;
 }
 n12_rec_flush_can_locked(r);
 n12_stock_transport_gap_locked(&s->rx,r);
 s->can_dropped=atomic_load_explicit(&r->can_dropped,memory_order_relaxed);
 s->last_valid=0;s->key_seen=0;s->fault=0;
 n12_qkeys_qualify(&s->model,a1);return 1;
}
/* Check discontinuity before retrying any pending batch. */
static inline int n12_rec_service_locked(N12Recovery *s,N12Runtime *r,const N12Bus *bus,uint32_t now){
 if(s->can_dropped!=atomic_load_explicit(&r->can_dropped,memory_order_relaxed))
  n12_rec_fault_locked(s,r,N12_REC_CAN);
 if(s->fault)return N12_REC_BLOCKED;
 if(!s->pending.count)return N12_REC_READY;
 if((uint32_t)(now-s->pending_since)>=s->max_wait){
  n12_rec_fault_locked(s,r,N12_REC_TX);return N12_REC_BLOCKED;
 }
 if(!n12_stock_batch_enqueue_locked(r,bus,2,0,&s->pending))return N12_REC_PENDING;
 s->pending.count=0;s->pending.can3f0=0;return N12_REC_READY;
}
/* All model-generated messages have valid length. Only one retained batch;
 * caller does not apply another event while pending is blocked. */
static inline void n12_rec_submit_locked(N12Recovery *s,N12Runtime *r,const N12Bus *bus,const N12StockBatch *b,uint32_t now){
 if(b->count&&!n12_stock_batch_enqueue_locked(r,bus,2,0,b)){
  s->pending=*b;s->pending_since=now;
 }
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
 N12StockBatch b;
 unsigned flags=n12_qkeys_rx(&s->model,(uint16_t)id,v->bytes+11,v->bytes[10],v->tick,now,&b);
 if(id==0x470&&(flags&N12_STOCK_ACCEPTED)){s->key_tick[0]=v->tick;s->key_seen|=1u;}
 n12_can_consume(&r->can);
 n12_rec_submit_locked(s,r,bus,&b,now);return 1;
}
static inline int n12_rec_adc_locked(N12Recovery *s,N12Runtime *r,const N12Bus *bus,unsigned selector,uint16_t sample,uint32_t now){
 if(n12_rec_service_locked(s,r,bus,now)!=N12_REC_READY)return 0;
 N12StockBatch b;
 n12_qkeys_sample(&s->model,selector,sample,&b);
 if(selector==4||selector==10){unsigned i=selector==4?1:2;s->key_tick[i]=now;s->key_seen|=(uint8_t)(1u<<i);}
 n12_rec_submit_locked(s,r,bus,&b,now);return 1;
}
/* Candidate CAN/SPI output only; no transmission. Suppress candidates when
 * their coupled UART batch is retained. Coalesced events are not replayed. */
static inline unsigned n12_rec_event_locked(N12Recovery *s,N12Runtime *r,const N12Bus *bus,const N12LcdFrames *base,const uint8_t aux[3],uint32_t now,int e10,int e50,unsigned events,N12LcdOutput *out){
 if(n12_rec_service_locked(s,r,bus,now)!=N12_REC_READY)return 0;
 if(!base){n12_rec_fault_locked(s,r,N12_REC_CAN);return 0;}
 N12StockBatch b;
 unsigned mask=n12_qkeys_event(&s->model,base,aux,now,e10,e50,events,&b,out);
 n12_rec_submit_locked(s,r,bus,&b,now);
 return s->pending.count?0:mask;
}
/* RX discontinuity is reported independently; caller decides if actual
 * host/link loss occurred and invokes fault(N12_REC_LINK) if so. */
static inline int n12_rec_rx_locked(N12Recovery *s,N12Runtime *r,unsigned budget,N12StockRequest *out){
 return n12_stock_transport_poll_locked(&s->rx,r,budget,out);
}
#endif
