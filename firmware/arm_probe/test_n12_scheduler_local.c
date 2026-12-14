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
 N12LcdFrames base={0};uint8_t aux[3]={12,6,2};
 N12SchedulerInput in={&base,aux,0,4095,4095,1,0,0,0,0};
 N12SchedulerOutput out;uint8_t c;
 uint8_t gate[]={0},amb[]={0x80,0,0,0,0,0,240,0},climate[]={0x54,0x22,1,0x20},trip[]={1,34,255,254,0,121,1,194};
 n12_life_init(&l);n12_sched_init(&s);m.board=1;
 assert(n12_life_start_locked(&l,&r,&o,&irq,4,2,20,1));
 m.uart[0]=0xc0;assert(n12_life_sync_locked(&l,&r,&o.bus,1,0));
 while(N12ByteQueue_pop(&r.tx,&c)){}
 frame(&r,0x401,gate,1,0);frame(&r,0x433,amb,8,0);frame(&r,0x2a0,climate,4,0);frame(&r,0x400,trip,8,0);
 n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
 assert(out.can_count==4);
 while(N12ByteQueue_pop(&r.tx,&c)){}
 assert(n12_adapter_host_info_policy(&l.recovery.model.core,1));
 assert(n12_qkeys_gesture_exclusive(&l.recovery.model,1000,5000));
 assert(n12_qkeys_local_enable(&l.recovery.model));
 assert(!n12_qkeys_pulse_enable(&l.recovery.model));
 assert(!n12_adapter_host_info_start(&l.recovery.model.core,0,0));
 unsigned seen=0;
 for(unsigned t=1;t<=1800;t++){
  atomic_store(&r.tick,t);in.base_tick=t;in.adc_tick=t;
  in.adc4=t>=10&&t<1020?2176:t>=1100&&t<1120?969:t>=1300&&t<1320?1470:4095;
  if(t==1){const uint8_t wire[]={0xfd,5,0x85,23,59,(uint8_t)(5+0x85+23+59)};
   for(unsigned j=0;j<sizeof wire;j++)assert(N12ByteQueue_push(&r.rx,wire[j]));}
  n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
  assert(l.state==N12_LIFE_RUN);
  if(t==1)assert(out.rx_result==N12_RX_FRAME&&l.recovery.model.clock.valid);
  if(t==1120)assert(l.recovery.model.local.page.mode==1);
  if(t==1320)assert(!l.recovery.model.local.page.mode);
  if((out.lcd_mask&1)&&out.lcd.can_id==0x28f)assert(!(out.lcd.can_data[4]&8));
  if((out.lcd_mask&2)&&(out.lcd.layers&N12_LCD_LOCAL_NUMERIC))seen|=1u<<l.recovery.model.local.page.mode;
  assert(!N12ByteQueue_pop(&r.tx,&c));
 }
 assert(seen==3&&l.recovery.model.local.active&&!l.recovery.model.pulse.stats.accepted);
 atomic_fetch_add(&r.uart_errors,1);
 n12_sched_step_locked(&s,&l,&r,&o.bus,&in,&out);
 assert(l.state==N12_LIFE_FAULT&&!l.recovery.model.local.active&&!l.recovery.model.clock.valid&&!l.recovery.model.core.local_owner);
 puts("Scheduler local LCD: parsed clock, ADC gestures, exclusive route, SPI candidates and fault");
}
