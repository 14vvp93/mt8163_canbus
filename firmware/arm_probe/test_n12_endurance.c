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
static void frame(N12Runtime *r,uint16_t id,const uint8_t *d,unsigned n,uint32_t now){
 N12Sample v={0};v.tick=now;v.bytes[0]=(uint8_t)id;v.bytes[1]=(uint8_t)(id>>8);v.bytes[10]=(uint8_t)n;
 for(unsigned i=0;i<n;i++)v.bytes[11+i]=d[i];
 assert(N12CanQueue_push(&r->can,v));
}
int main(void){
 Mock m={0};N12Lifecycle l;N12Runtime r;N12Scheduler s;
 N12CoreOps o={{&m,rd,wr},&m,qualified,yes,yes};N12IrqOps irq={&m,mask,clear,priority,unmask};
 N12LcdFrames base={0};uint8_t aux[]={12,6,2},d[]={0x80,0,0,0,0,0,240,0},c;
 N12SchedulerInput in={&base,aux,0,4095,4095,1,0,0,20,100};
 N12SchedulerOutput out;uint32_t limits[9]={0};BkSnapshot snap;
 n12_life_init(&l);n12_sched_init(&s);m.board=1;
 for(unsigned cycle=0;cycle<256;cycle++){
  assert(n12_life_start_locked(&l,&r,&o,&irq,4,2,20,1));
  m.uart[0]=0xc0;assert(n12_life_sync_locked(&l,&r,&o.bus,1,0));
  assert(l.session==cycle+1);
  while(N12ByteQueue_pop(&r.tx,&c)){}
  uint32_t start=UINT32_MAX-500u;
  for(unsigned j=0;j<1000;j++){
   uint32_t now=start+j;
   atomic_store(&r.tick,now);in.base_tick=in.adc_tick=now;in.adc4=4095;
   if(j%20==0)frame(&r,0x433,d,8,now);
   n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
   assert(l.state==N12_LIFE_RUN&&out.adc_count==1);
   if(j%20==0)assert(n12_life_vehicle_locked(&l,&r,limits,&snap)&&snap.door_raw==128);
   while(N12ByteQueue_pop(&r.tx,&c)){}
   n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
   assert(!out.adc_count&&!out.lcd_mask);
  }
  unsigned fault=cycle%4;
  if(fault==0){
   for(unsigned k=0;k<15;k++)frame(&r,0x433,d,8,in.base_tick);
   N12Sample v={0};assert(!N12CanQueue_push(&r.can,v));
   atomic_fetch_add(&r.can_dropped,1);
  }else if(fault==1){
   for(unsigned k=0;k<127;k++)assert(N12ByteQueue_push(&r.rx,0));
   assert(!N12ByteQueue_push(&r.rx,0));atomic_fetch_add(&r.uart_dropped,1);
  }else if(fault==2){
   atomic_fetch_add(&r.can_dropped,1);atomic_fetch_add(&r.uart_errors,1);
  }else{
   l.recovery.model.keys.held[1]=0x11;
   l.recovery.key_seen|=2;l.recovery.key_tick[1]=in.base_tick;
   for(unsigned k=1;k<=20;k++){
    atomic_store(&r.tick,in.base_tick+k);
    in.adc_tick=in.base_tick+k;in.adc4=65535;
    n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
    if(k<20)assert(l.state==N12_LIFE_RUN);
   }
  }
  n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
  assert(l.state==N12_LIFE_FAULT&&!out.lcd_mask&&!l.recovery.vehicle.raw.valid);
  unsigned expected=fault==1?N12_REC_LINK:fault==2?(N12_REC_CAN|N12_REC_LINK):N12_REC_CAN;
  assert(l.recovery.fault==expected);
  assert(!n12_life_vehicle_locked(&l,&r,limits,&snap));
  assert(n12_life_stop_locked(&l,&r));
  while(N12ByteQueue_pop(&r.tx,&c)){}
  m.uart[0]=0x80;assert(!n12_life_finish_locked(&l,&r,&o.bus,&irq));
  m.uart[0]=0xc0;assert(n12_life_finish_locked(&l,&r,&o.bus,&irq));
  assert(l.state==N12_LIFE_STOPPED);
 }
 puts("Scheduler endurance: 256 sessions, 512000 foreground steps, wrap and four loss scenarios");
}
