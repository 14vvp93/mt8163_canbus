#include "n12_lifecycle.h"
#include <assert.h>
#include <stdio.h>
typedef struct {uint32_t can[160],uart[8],tim[16];unsigned masked,unmasked;int board,fail_timer;unsigned stuck_stop;} Mock;
static uint32_t rd(void *p,uintptr_t a){
 Mock *m=p;
 if(a>=N12_CAN_BASE&&a<N12_CAN_BASE+sizeof m->can)return m->can[(a-N12_CAN_BASE)/4];
 if(a>=N12_UART_BASE&&a<N12_UART_BASE+sizeof m->uart)return m->uart[(a-N12_UART_BASE)/4];
 if(a>=N12_TIM_BASE&&a<N12_TIM_BASE+sizeof m->tim)return m->tim[(a-N12_TIM_BASE)/4];
 assert(0);return 0;
}
static void wr(void *p,uintptr_t a,uint32_t v){
 Mock *m=p;
 if((m->stuck_stop&1u)&&a==N12_CAN_BASE+0x14&&!(v&2u))return;
 if((m->stuck_stop&2u)&&a==N12_UART_BASE+0xc&&!v)return;
 if((m->stuck_stop&4u)&&a==N12_TIM_BASE+0xc&&!v)return;
 if((m->stuck_stop&8u)&&a==N12_TIM_BASE&&!v)return;
 if(a>=N12_CAN_BASE&&a<N12_CAN_BASE+sizeof m->can){
  m->can[(a-N12_CAN_BASE)/4]=v;
  if(a==N12_CAN_BASE)m->can[1]=v&1u;
 }else if(a>=N12_UART_BASE&&a<N12_UART_BASE+sizeof m->uart)m->uart[(a-N12_UART_BASE)/4]=v;
 else if(a>=N12_TIM_BASE&&a<N12_TIM_BASE+sizeof m->tim){
  if(!(m->fail_timer&&a==N12_TIM_BASE&&v))m->tim[(a-N12_TIM_BASE)/4]=v;
 }
 else assert(0);
}
static int qualified(void *p){return ((Mock*)p)->board;}
static int yes(void *p){(void)p;return 1;}
static void mask(void *p,unsigned n){(void)n;((Mock*)p)->masked++;}
static void unmask(void *p,unsigned n){(void)n;((Mock*)p)->unmasked++;}
static void clear(void *p,unsigned n){(void)p;(void)n;}
static void priority(void *p,unsigned n,unsigned v){(void)p;(void)n;(void)v;}
int main(void){
 Mock m={0};N12Lifecycle s;N12Runtime r;
 N12CoreOps o={{&m,rd,wr},&m,qualified,yes,yes};
 N12IrqOps irq={&m,mask,clear,priority,unmask};
 n12_life_init(&s);
 assert(!n12_life_start_locked(&s,&r,&o,&irq,4,7,20,0));
 assert(!n12_life_start_locked(&s,&r,&o,&irq,4,7,20,1)&&s.state==N12_LIFE_FAULT);
 assert(!n12_life_reset_confirmed(&s,0)&&n12_life_reset_confirmed(&s,1));
 m.board=1;m.fail_timer=1;
 assert(!n12_life_start_locked(&s,&r,&o,&irq,4,7,20,1));
 assert(s.state==N12_LIFE_FAULT&&s.startup==N12_INIT_ACTIVATE&&!s.prepared);
 assert(m.masked==3&&!m.unmasked);
 assert(!n12_life_start_locked(&s,&r,&o,&irq,4,7,20,1));
 assert(!n12_life_stop_locked(&s,&r));
 assert(!n12_life_reset_confirmed(&s,0));
 assert(n12_life_reset_confirmed(&s,1));
 m.fail_timer=0;m.masked=0;
 N12StockRequest request;N12LcdOutput out;
 for(unsigned i=0;i<10;i++){
  assert(n12_life_start_locked(&s,&r,&o,&irq,4,7,20,1)&&s.state==N12_LIFE_SYNC);
  assert(!n12_life_start_locked(&s,&r,&o,&irq,4,7,20,1));
  assert(!n12_life_can_locked(&s,&r,&o.bus,0));
  assert(!n12_life_adc_locked(&s,&r,&o.bus,4,0,0));
  assert(!n12_life_event_locked(&s,&r,&o.bus,0,0,0,1,1,7,&out));
  assert(n12_life_rx_locked(&s,&r,&o.bus,0,1,&request)==N12_RX_MORE);
  m.uart[0]=0x80;assert(!n12_life_sync_locked(&s,&r,&o.bus,1,0));
  m.uart[0]=0xc0;assert(!n12_life_sync_locked(&s,&r,&o.bus,0,0));
  assert(n12_life_sync_locked(&s,&r,&o.bus,1,0)&&s.state==N12_LIFE_RUN);
  assert(n12_life_service_locked(&s,&r,&o.bus,0)==N12_REC_READY);
  uint32_t limits[9]={10,10,10,10,10,10,10,10,10};BkSnapshot snap;
  N12Sample v={0};v.bytes[0]=1;v.bytes[1]=2;v.bytes[10]=8;v.bytes[11]=5;
  assert(N12CanQueue_push(&r.can,v));
  assert(n12_life_can_locked(&s,&r,&o.bus,0));
  assert(n12_life_vehicle_locked(&s,&r,limits,&snap)&&snap.fresh==1&&snap.fields.rpm_raw==1280);
  BkBodyEvidence body;
  assert(n12_life_body_locked(&s,&r,10,10,&body)&&!body.fresh);
  v=(N12Sample){0};v.bytes[0]=0x33;v.bytes[1]=4;v.bytes[10]=8;v.bytes[11]=0x40;
  assert(N12CanQueue_push(&r.can,v)&&n12_life_can_locked(&s,&r,&o.bus,0));
  v.bytes[0]=0x3e;v.bytes[10]=6;v.bytes[15]=0x10;
  assert(N12CanQueue_push(&r.can,v)&&n12_life_can_locked(&s,&r,&o.bus,0));
  assert(n12_life_body_locked(&s,&r,10,10,&body)&&body.fresh==3&&body.mask433==0x40&&body.mask43e==0x80&&body.disagreement==0xc0);
  if(i%3==0){
   atomic_fetch_add(&r.can_dropped,1);
   assert(!n12_life_vehicle_locked(&s,&r,limits,&snap));
   assert(!n12_life_can_locked(&s,&r,&o.bus,1)&&s.state==N12_LIFE_FAULT);
  }else if(i%3==1){
   atomic_fetch_add(&r.uart_errors,1);
   assert(n12_life_rx_locked(&s,&r,&o.bus,1,1,&request)==N12_RX_GAP&&s.state==N12_LIFE_FAULT);
  }else{
   assert(!n12_life_event_locked(&s,&r,&o.bus,0,0,1,1,1,7,&out)&&s.state==N12_LIFE_FAULT);
  }
  assert(!n12_life_vehicle_locked(&s,&r,limits,&snap));
  assert(!n12_life_adc_locked(&s,&r,&o.bus,4,0,1));
  assert(!n12_life_body_locked(&s,&r,10,10,&body)&&!s.recovery.body.seen);
  atomic_store(&r.tick,UINT32_MAX-9u);
  assert(!n12_life_reset_confirmed(&s,1));
  assert(n12_life_stop_locked(&s,&r)&&s.state==N12_LIFE_DRAIN);
  assert(!n12_life_finish_locked(&s,&r,&o.bus,&irq));
  assert(n12_life_drain_locked(&s,&r,&o.bus)==N12_DRAIN_WAIT);
  atomic_store(&r.tick,10);
  assert(n12_life_drain_locked(&s,&r,&o.bus)==N12_DRAIN_EXPIRED);
  assert(!n12_life_can_locked(&s,&r,&o.bus,10));
  uint8_t c;unsigned n=0;while(N12ByteQueue_pop(&r.tx,&c))n++;
  assert(n==5);
  m.uart[0]=0x80;assert(!n12_life_finish_locked(&s,&r,&o.bus,&irq));
  m.uart[0]=0xc0;assert(n12_life_drain_locked(&s,&r,&o.bus)==N12_DRAIN_IDLE);assert(n12_life_finish_locked(&s,&r,&o.bus,&irq)&&s.state==N12_LIFE_STOPPED);
  assert(!s.prepared&&!m.uart[3]&&!m.tim[0]);
 }
 assert(m.masked==60&&m.unmasked==30);
 /* Every nonempty combination of stuck source controls is detected.
  * External mock reset is required before the next session. */
 for(unsigned faults=1;faults<16;faults++){
  assert(n12_life_start_locked(&s,&r,&o,&irq,4,7,20,1));
  m.uart[0]=0xc0;assert(n12_life_sync_locked(&s,&r,&o.bus,1,0));
  assert(n12_life_stop_locked(&s,&r));
  uint8_t c;while(N12ByteQueue_pop(&r.tx,&c)){}
  unsigned enabled=m.unmasked;
  m.stuck_stop=faults;
  assert(!n12_life_finish_locked(&s,&r,&o.bus,&irq));
  assert(s.state==N12_LIFE_FAULT&&!s.prepared&&s.stop_faults==faults);
  assert(!n12_life_start_locked(&s,&r,&o,&irq,4,7,20,1));
  assert(!n12_life_stop_locked(&s,&r));
  assert(!n12_life_finish_locked(&s,&r,&o.bus,&irq));
  assert(!n12_life_reset_confirmed(&s,0)&&m.unmasked==enabled);
  /* Model external reset, not an actual peripheral write procedure. */
  m.stuck_stop=0;m.can[5]=0;m.uart[3]=0;m.tim[3]=0;m.tim[0]=0;
  assert(n12_life_reset_confirmed(&s,1)&&!s.stop_faults);
 }
 /* Direct RUN entry points must all reject discontinuity before a
  * valid retained batch can be published into available TX space. */
 unsigned cases=0;
 for(unsigned gaps=0;gaps<8;gaps++)for(unsigned path=0;path<6;path++)for(unsigned published=0;published<2;published++){
  if(!gaps&&path!=5)continue; /* path 5: missing LCD base */
  assert(n12_life_start_locked(&s,&r,&o,&irq,4,7,20,1));
  m.uart[0]=0xc0;assert(n12_life_sync_locked(&s,&r,&o.bus,1,0));
  uint8_t c;while(N12ByteQueue_pop(&r.tx,&c)){}
  N12Sample v={0};v.bytes[0]=1;v.bytes[1]=2;v.bytes[10]=8;v.bytes[11]=5;
  assert(N12CanQueue_push(&r.can,v)&&n12_life_can_locked(&s,&r,&o.bus,0));
  uint32_t limits[9]={10,10,10,10,10,10,10,10,10};BkSnapshot snap;
  assert(n12_life_vehicle_locked(&s,&r,limits,&snap)&&snap.fresh==1);
  assert(N12ByteQueue_push(&r.rx,0xfd));
  assert(n12_life_rx_locked(&s,&r,&o.bus,0,1,&request)==N12_RX_MORE);
  assert(s.recovery.rx.rx.state==1&&N12ByteQueue_push(&r.rx,0xaa));
  assert(N12CanQueue_push(&r.can,v));
  if(published)assert(N12ByteQueue_push(&r.tx,0x5a));
  unsigned head=atomic_load(&r.tx.head),tail=atomic_load(&r.tx.tail);
  uint8_t raw=0x31;
  n12_stock_message(&s.recovery.pending,0x12,&raw,1);
  s.recovery.pending_since=0;
  if(gaps&1u)atomic_fetch_add(&r.can_dropped,1);
  if(gaps&2u)atomic_fetch_add(&r.uart_errors,1);
  if(gaps&4u)atomic_fetch_add(&r.uart_dropped,1);
  unsigned expected=((gaps&1u)||path==5?N12_REC_CAN:0)|(gaps&6u?N12_REC_LINK:0);
  if(gaps)assert(!n12_life_vehicle_locked(&s,&r,limits,&snap)&&s.state==N12_LIFE_RUN);
  N12LcdFrames base={0};uint8_t aux[3]={0};
  switch(path){
  case 0:assert(n12_life_service_locked(&s,&r,&o.bus,1)==N12_REC_BLOCKED);break;
  case 1:assert(!n12_life_can_locked(&s,&r,&o.bus,1));break;
  case 2:assert(!n12_life_adc_locked(&s,&r,&o.bus,4,0,1));break;
  case 3:assert(!n12_life_event_locked(&s,&r,&o.bus,&base,aux,1,1,1,7,&out));break;
  case 4:assert(n12_life_rx_locked(&s,&r,&o.bus,1,16,&request)==(gaps&6u?N12_RX_GAP:N12_RX_MORE));break;
  case 5:assert(!n12_life_event_locked(&s,&r,&o.bus,0,aux,1,1,1,7,&out));break;
  }
  assert(s.state==N12_LIFE_FAULT&&s.recovery.fault==expected);
  assert(!s.recovery.pending.count&&!n12_can_peek(&r.can));
  assert(!n12_life_vehicle_locked(&s,&r,limits,&snap));
  assert(atomic_load(&r.tx.head)==head&&atomic_load(&r.tx.tail)==tail);
  if(gaps&6u)assert(!s.recovery.rx.rx.state&&atomic_load(&r.rx.head)==atomic_load(&r.rx.tail));
  if(published){assert(N12ByteQueue_pop(&r.tx,&c)&&c==0x5a);}
  assert(!N12ByteQueue_pop(&r.tx,&c));
  assert(n12_life_stop_locked(&s,&r)&&n12_life_finish_locked(&s,&r,&o.bus,&irq));
  cases++;
 }
 assert(cases==86);
 puts("Lifecycle: qualification, fault, UART drain and 10 restart cycles and 86 direct fault gates passed");
}
