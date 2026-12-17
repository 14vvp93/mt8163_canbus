#ifndef N12_TELEMETRY_H
#define N12_TELEMETRY_H
#include "n12_core.h"
enum {N12_TELEMETRY_SLOTS=10,N12_SEND_INTERVAL=20,N12_REFRESH_INTERVAL=500,N12_SAMPLE_MAX_AGE=2000};
typedef struct {uint8_t data[8],dirty,seen,sent;uint32_t tick,last_sent;} N12TelemetrySlot;
typedef struct {N12TelemetrySlot slot[N12_TELEMETRY_SLOTS];uint32_t last_send,coalesced;uint8_t cursor,started;} N12Telemetry;
static const uint16_t n12_ids[N12_TELEMETRY_SLOTS]={0x201,0x420,0x265,0x433,0x285,0x400,0x460,0x2a0,0x295,0x43e};
static const uint8_t n12_dlcs[N12_TELEMETRY_SLOTS]={8,8,2,8,3,8,8,4,7,8};
static inline void n12_telemetry_observe(void *ctx,const uint8_t *r,unsigned n,uint32_t tick){
 N12Telemetry *t=ctx;
 if(!t||!r||n!=20||r[2]||r[3]||r[8]||r[9])return;
 unsigned id=r[0]|((unsigned)r[1]<<8);
 for(unsigned i=0;i<N12_TELEMETRY_SLOTS;i++)if(id==n12_ids[i]&&r[10]==n12_dlcs[i]){
  N12TelemetrySlot *s=&t->slot[i];
  if(s->seen&&(uint32_t)(tick-s->tick)>UINT32_MAX/2u)return;
  if(s->seen&&(!s->sent||s->dirty))t->coalesced++;
  if(!s->seen)s->dirty=1;
  for(unsigned j=0;j<r[10];j++){if(s->data[j]!=r[11+j])s->dirty=1;s->data[j]=r[11+j];}
  s->seen=1;s->tick=tick;return;
 }
}
/* Call after HELLO reply is queued, to resend current fresh state. */
static inline void n12_telemetry_resync(N12Telemetry *t){
 for(unsigned i=0;i<N12_TELEMETRY_SLOTS;i++)t->slot[i].sent=0;
}
/* Service even when not negotiated or the TX queue is full. A discarded
 * sample cannot revive after a full timer wrap. */
static inline void n12_telemetry_expire(N12Telemetry *t,uint32_t now){
 for(unsigned i=0;i<N12_TELEMETRY_SLOTS;i++){
  N12TelemetrySlot *s=&t->slot[i];
  if(s->seen&&(uint32_t)(now-s->tick)>N12_SAMPLE_MAX_AGE)
   s->seen=s->dirty=s->sent=0;
 }
}
/* Foreground only, UART IRQ masked by caller. Round robin prevents starvation. */
static inline int n12_telemetry_send_locked(N12Telemetry *t,N12Link *l,N12Runtime *r,const N12Bus *b,uint32_t now){
 n12_telemetry_expire(t,now);
 if(!l->session.ready||l->pending||(t->started&&(uint32_t)(now-t->last_send)<N12_SEND_INTERVAL))return 0;
 for(unsigned k=0;k<N12_TELEMETRY_SLOTS;k++){
  unsigned i=(t->cursor+k)%N12_TELEMETRY_SLOTS;N12TelemetrySlot *s=&t->slot[i];
  if(!s->seen||(uint32_t)(now-s->tick)>N12_SAMPLE_MAX_AGE)continue;
  if(s->sent&&!s->dirty&&(uint32_t)(now-s->last_sent)<N12_REFRESH_INTERVAL)continue;
  N12Frame f={.type=N12_TELEMETRY,.seq=l->session.next_seq,.len=(uint8_t)(7+n12_dlcs[i])};
  n12_put32(f.data,s->tick);f.data[4]=(uint8_t)n12_ids[i];f.data[5]=(uint8_t)(n12_ids[i]>>8);f.data[6]=n12_dlcs[i];
  for(unsigned j=0;j<n12_dlcs[i];j++)f.data[7+j]=s->data[j];
  uint8_t wire[N12_WIRE_MAX];unsigned n=n12_encode(&f,wire);
  if(!n12_core_enqueue_frame_locked(r,b,wire,n))return 0;
  l->session.next_seq++;s->dirty=0;s->sent=1;s->last_sent=now;
  t->cursor=(uint8_t)((i+1)%N12_TELEMETRY_SLOTS);t->last_send=now;t->started=1;return 1;
 }
 return 0;
}
typedef struct {uint32_t last_sent;uint8_t sent;} N12Diagnostics;
/* Last counter is coalesced pending samples, not physical CAN loss. */
static inline int n12_diagnostics_send_locked(N12Diagnostics *d,const N12Telemetry *t,N12Link *l,N12Runtime *r,const N12Bus *b,uint32_t now){
 if(!l->session.ready||l->pending||(d->sent&&(uint32_t)(now-d->last_sent)<1000))return 0;
 N12Frame f={.type=N12_DIAGNOSTICS,.len=16,.seq=l->session.next_seq};
 n12_put32(f.data,now);
 n12_put32(f.data+4,atomic_load_explicit(&r->can_dropped,memory_order_relaxed));
 n12_put32(f.data+8,atomic_load_explicit(&r->uart_dropped,memory_order_relaxed));
 n12_put32(f.data+12,t->coalesced);
 uint8_t wire[N12_WIRE_MAX];unsigned n=n12_encode(&f,wire);
 if(!n12_core_enqueue_frame_locked(r,b,wire,n))return 0;
 l->session.next_seq++;d->sent=1;d->last_sent=now;return 1;
}
#endif
