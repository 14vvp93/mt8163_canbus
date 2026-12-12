#include "n12_scheduler.h"
#include <assert.h>
#include <stdio.h>
typedef struct {uint32_t can[160],uart[8],tim[16];unsigned masked,unmasked;int board;} Mock;
static uint32_t rd(void *p,uintptr_t a){
 Mock *m=p;
 if(a>=N12_CAN_BASE&&a<N12_CAN_BASE+sizeof m->can)return m->can[(a-N12_CAN_BASE)/4];
 if(a>=N12_UART_BASE&&a<N12_UART_BASE+sizeof m->uart)return m->uart[(a-N12_UART_BASE)/4];
 if(a>=N12_TIM_BASE&&a<N12_TIM_BASE+sizeof m->tim)return m->tim[(a-N12_TIM_BASE)/4];
 assert(0);return 0;
}
static void wr(void *p,uintptr_t a,uint32_t v){
 Mock *m=p;
 if(a>=N12_CAN_BASE&&a<N12_CAN_BASE+sizeof m->can){
  m->can[(a-N12_CAN_BASE)/4]=v;
  if(a==N12_CAN_BASE)m->can[1]=v&1u;
 }else if(a>=N12_UART_BASE&&a<N12_UART_BASE+sizeof m->uart)m->uart[(a-N12_UART_BASE)/4]=v;
 else if(a>=N12_TIM_BASE&&a<N12_TIM_BASE+sizeof m->tim)m->tim[(a-N12_TIM_BASE)/4]=v;
 else assert(0);
}
static int qualified(void *p){return ((Mock*)p)->board;}
static int yes(void *p){(void)p;return 1;}
static void mask(void *p,unsigned n){(void)n;((Mock*)p)->masked++;}
static void unmask(void *p,unsigned n){(void)n;((Mock*)p)->unmasked++;}
static void clear(void *p,unsigned n){(void)p;(void)n;}
static void priority(void *p,unsigned n,unsigned v){(void)p;(void)n;(void)v;}
int main(void){
 Mock m={0};N12Lifecycle l;N12Runtime r;N12Scheduler s;
 N12CoreOps o={{&m,rd,wr},&m,qualified,yes,yes};
 N12IrqOps irq={&m,mask,clear,priority,unmask};
 N12LcdFrames base={0};uint8_t aux[3]={0};
 N12SchedulerInput in={&base,aux,0,4095,4095,3,0,0,0,0};
 N12SchedulerOutput out;
 n12_life_init(&l);n12_sched_init(&s);m.board=1;
 assert(n12_life_start_locked(&l,&r,&o,&irq,4,7,20,1));
 n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);assert(!s.armed&&!out.can_count);
 m.uart[0]=0xc0;assert(n12_life_sync_locked(&l,&r,&o.bus,1,0));
 uint8_t c;while(N12ByteQueue_pop(&r.tx,&c)){}
 N12Sample v={0};v.bytes[0]=1;v.bytes[1]=4;v.bytes[10]=4;
 for(unsigned i=0;i<6;i++)assert(N12CanQueue_push(&r.can,v));
 for(unsigned i=0;i<20;i++)assert(N12ByteQueue_push(&r.rx,0));
 n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
 assert(out.can_count==4&&!out.adc_count&&atomic_load(&r.rx.tail)==16);
 n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
 assert(out.can_count==2&&out.adc_count==2&&atomic_load(&r.rx.tail)==20);
 n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
 assert(!out.adc_count);
 atomic_store(&r.tick,100);in.base_tick=100;
 n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
 assert(s.last10==100&&s.last50==100&&!out.adc_count);
 n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
 assert(!out.lcd_mask);
 /* Both discontinuities must win over any pending retry. */
 l.recovery.pending.count=1;l.recovery.pending_since=100;
 atomic_fetch_add(&r.can_dropped,1);atomic_fetch_add(&r.uart_errors,1);
 n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
 assert(l.state==N12_LIFE_FAULT&&(l.recovery.fault&(N12_REC_CAN|N12_REC_LINK))==(N12_REC_CAN|N12_REC_LINK));
 assert(!l.recovery.pending.count&&!out.can_count&&!out.adc_count&&!out.lcd_mask);
 /* Stop/restart without an intervening scheduler call: new session resets phase. */
 assert(n12_life_stop_locked(&l,&r));
 while(N12ByteQueue_pop(&r.tx,&c)){}
 m.uart[0]=0xc0;assert(n12_life_finish_locked(&l,&r,&o.bus,&irq));
 assert(n12_life_start_locked(&l,&r,&o,&irq,4,7,20,1));
 assert(n12_life_sync_locked(&l,&r,&o.bus,1,0));
 in.base_tick=0;in.adc_tick=0;
 n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
 assert(s.last10==0&&s.last50==0&&s.session==l.session);
 atomic_store(&r.tick,N12_LCD_MAX_AGE+1u);
 l.recovery.pending.count=1;
 n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
 assert(l.state==N12_LIFE_FAULT&&!l.recovery.pending.count);
 n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);assert(!s.armed);
 /* Synthetic held key: source silence must invalidate pending output. */
 assert(n12_life_stop_locked(&l,&r));
 while(N12ByteQueue_pop(&r.tx,&c)){}
 m.uart[0]=0xc0;assert(n12_life_finish_locked(&l,&r,&o.bus,&irq));
 assert(n12_life_start_locked(&l,&r,&o,&irq,4,7,20,1));
 assert(n12_life_sync_locked(&l,&r,&o.bus,1,0));
 in.base_tick=0;in.key_timeout=20;
 l.recovery.model.keys.held[0]=0x30;l.recovery.key_seen=1;l.recovery.key_tick[0]=0;
 atomic_store(&r.tick,20);in.base_tick=20;
 l.recovery.pending.count=1;
 n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
 assert(l.state==N12_LIFE_FAULT&&!l.recovery.pending.count&&!l.recovery.model.keys.held[0]);
 /* Exercise bounded steady-state delivery with wrap, full RX bursts
  * and mixed foreground inputs; no actual peripheral traffic. */
 assert(n12_life_stop_locked(&l,&r));
 while(N12ByteQueue_pop(&r.tx,&c)){}
 m.uart[0]=0xc0;assert(n12_life_finish_locked(&l,&r,&o.bus,&irq));
 assert(n12_life_start_locked(&l,&r,&o,&irq,4,7,20,1));
 assert(n12_life_sync_locked(&l,&r,&o.bus,1,0));
 while(N12ByteQueue_pop(&r.tx,&c)){}
 in.key_timeout=0;in.adc_mask=3;
 for(unsigned i=0;i<10000;i++){
  uint32_t now=UINT32_MAX-5000u+i;
  atomic_store(&r.tick,now);in.base_tick=now;in.adc_tick=now;
  v.tick=now;
  for(unsigned j=0;j<4;j++)assert(N12CanQueue_push(&r.can,v));
  for(unsigned j=0;j<16;j++)assert(N12ByteQueue_push(&r.rx,0));
  n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
  assert(l.state==N12_LIFE_RUN&&out.can_count==4&&out.adc_count==2);
  assert(!n12_can_peek(&r.can)&&out.rx_result==N12_RX_MORE);
  assert(atomic_load(&r.rx.head)==atomic_load(&r.rx.tail));
  while(N12ByteQueue_pop(&r.tx,&c)){}
 }
 /* Simultaneous stale base and UART loss retain both diagnostics. */
 in.base_tick-=N12_LCD_MAX_AGE+1u;
 atomic_fetch_add(&r.uart_errors,1);
 l.recovery.pending.count=1;
 n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
 assert(l.state==N12_LIFE_FAULT&&(l.recovery.fault&(N12_REC_CAN|N12_REC_LINK))==(N12_REC_CAN|N12_REC_LINK));
 assert(!l.recovery.pending.count);
 /* TX backpressure must not prevent parsing a complete RX request. */
 assert(n12_life_stop_locked(&l,&r));
 while(N12ByteQueue_pop(&r.tx,&c)){}
 m.uart[0]=0xc0;assert(n12_life_finish_locked(&l,&r,&o.bus,&irq));
 assert(n12_life_start_locked(&l,&r,&o,&irq,4,7,20,1));
 assert(n12_life_sync_locked(&l,&r,&o.bus,1,0));
 while(N12ByteQueue_pop(&r.tx,&c)){}
 in.base_tick=0;in.adc_tick=0;in.event_timeout=5;
 for(unsigned j=0;j<127;j++)assert(N12ByteQueue_push(&r.tx,0));
 uint8_t raw=0x31;
 n12_stock_message(&l.recovery.pending,0x12,&raw,1);
 l.recovery.pending_since=0;
 uint8_t wire[5];assert(n12_stock_uart_encode(2,1,0x85,&raw,1,wire,5)==5);
 for(unsigned j=0;j<5;j++)assert(N12ByteQueue_push(&r.rx,wire[j]));
 n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
 assert(out.rx_result==N12_RX_FRAME&&out.request.type==0x85&&out.request.data[0]==raw);
 assert(l.recovery.pending.count==1&&!out.adc_count&&s.waiting);
 while(N12ByteQueue_pop(&r.tx,&c)){}
 /* Sustained CAN backlog: bounded fail-closed deadline, not reordering. */
 for(unsigned i=1;i<=5;i++){
  atomic_store(&r.tick,i);in.base_tick=i;in.adc_tick=i;v.tick=i;
  while(!N12CanQueue_push(&r.can,v))break;
  if(i==1)for(unsigned j=0;j<10;j++)assert(N12CanQueue_push(&r.can,v));
  else if(i<5)for(unsigned j=0;j<3;j++)assert(N12CanQueue_push(&r.can,v));
  n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
  if(i<5)assert(l.state==N12_LIFE_RUN&&!out.adc_count&&s.waiting);
 }
 assert(l.state==N12_LIFE_FAULT&&!l.recovery.pending.count&&!n12_can_peek(&r.can));
 puts("Scheduler: bounded CAN/UART, coalescing, ordering and combined loss passed");
}
