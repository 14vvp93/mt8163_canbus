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
 for(unsigned starve=0;starve<2;starve++){
  Mock m={0};N12Lifecycle l;N12Runtime r;N12Scheduler s;
  N12CoreOps o={{&m,rd,wr},&m,qualified,yes,yes};
  N12IrqOps irq={&m,mask,clear,priority,unmask};
  N12LcdFrames base={0};uint8_t aux[3]={12,6,2};
  N12SchedulerInput in={&base,aux,0,4095,4095,1,0,0,0,0};
  N12SchedulerOutput out;uint8_t c;
  uint8_t gate[]={0},amb[]={0x80,0,0,0,0,0,240,0},climate[]={0x54,0x22,1,0x20};
  n12_life_init(&l);n12_sched_init(&s);m.board=1;
  assert(n12_life_start_locked(&l,&r,&o,&irq,4,2,20,1));
  m.uart[0]=0xc0;assert(n12_life_sync_locked(&l,&r,&o.bus,1,0));
  while(N12ByteQueue_pop(&r.tx,&c)){}
  frame(&r,0x401,gate,1,0);frame(&r,0x433,amb,8,0);frame(&r,0x2a0,climate,4,0);
  n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
  assert(out.can_count==3);
  assert(n12_adapter_host_info_policy(&l.recovery.model.core,1));
  assert(n12_qkeys_gesture_exclusive(&l.recovery.model,1000,5000));
  assert(n12_qkeys_pulse_enable(&l.recovery.model));
  unsigned high=0,low=0,spi=0,other=0;uint32_t first=0;
  for(unsigned t=1;t<=1900;t++){
   atomic_store(&r.tick,t);in.base_tick=t;in.adc_tick=t;
   in.adc4=t>=10&&t<1020?2176:t>=1100&&t<1120?969:4095;
   if(t%50==0){frame(&r,0x433,amb,8,t);frame(&r,0x2a0,climate,4,t);}
   if(starve&&t>=1121){
    /* Keep five queued records ahead of the four-record budget. */
    while((unsigned)((atomic_load(&r.can.head)-atomic_load(&r.can.tail))&15u)<5u)
     frame(&r,0x401,gate,1,t);
   }
   n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
   if(l.state==N12_LIFE_FAULT){assert(starve&&l.recovery.fault==N12_REC_INFO&&t==1520);break;}
   assert(l.state==N12_LIFE_RUN);
   if(out.lcd_mask&2)spi++;
   if(out.lcd_mask&1){
    if(out.lcd.can_id!=0x28f)other++;
    else if(out.lcd.can_data[4]&8){if(!high)first=t;high++;assert(!low);}
    else if(high){if(!low)assert(t-first==200);low++;}
   }
   assert(!N12ByteQueue_pop(&r.tx,&c));
   assert(l.recovery.model.core.stock.state.uart40[0]==128);
   assert(l.recovery.model.core.stock.state.climate_a[0]==22);
  }
  if(starve)assert(l.state==N12_LIFE_FAULT&&!l.recovery.model.pulse_enabled&&!high);
  else{
   assert(high==2&&low>=2&&spi&&other&&l.recovery.model.pulse.phase==N12_PULSE_IDLE);
   BkSnapshot snap;const uint32_t limits[9]={50,50,50,50,50,50,50,50,50};
   assert(n12_life_vehicle_locked(&l,&r,limits,&snap));
   assert(snap.door_raw==128&&snap.climate.setpoint_bcd==22&&snap.climate.setpoint_valid);
  }
 }
 puts("Scheduler INFO: natural LCD cycle, climate/door coexistence and backlog deadline");
}
