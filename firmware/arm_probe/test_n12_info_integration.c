#include "n12_recovery.h"
#include <assert.h>
#include <stdio.h>
typedef struct {uint32_t ctrl;} Mock;
static uint32_t rd(void *p,uintptr_t a){assert(a==N12_UART_BASE+0xc);return ((Mock*)p)->ctrl;}
static void wr(void *p,uintptr_t a,uint32_t v){assert(a==N12_UART_BASE+0xc);((Mock*)p)->ctrl=v;}
static void sample(N12Recovery *s,N12Runtime *r,N12Bus *b,unsigned value,uint32_t t){
 assert(n12_rec_adc_locked(s,r,b,4,(uint16_t)value,t));
}
static void empty(N12Runtime *r){uint8_t c;assert(!N12ByteQueue_pop(&r->tx,&c));}
static void key(N12Runtime *r,uint8_t raw){
 uint8_t expected[5],c;
 assert(n12_stock_uart_encode(2,0,0x12,&raw,1,expected,5)==5);
 for(unsigned i=0;i<5;i++)assert(N12ByteQueue_pop(&r->tx,&c)&&c==expected[i]);
}
static void press(N12Recovery *s,N12Runtime *r,N12Bus *b,unsigned value,uint32_t t){
 for(unsigned i=0;i<6;i++)sample(s,r,b,value,t+i);
 empty(r);
}
static unsigned event(N12Recovery *s,N12Runtime *r,N12Bus *b,uint32_t t,N12LcdOutput *o){
 N12LcdFrames base={0};uint8_t aux[]={12,6,2};
 s->model.core.display.can.phase=7;
 return n12_rec_event_locked(s,r,b,&base,aux,t,1,0,0,o);
}
static void fill(N12Runtime *r){while(N12ByteQueue_push(&r->tx,0x55)){}}
static void drain(N12Runtime *r){uint8_t c;while(N12ByteQueue_pop(&r->tx,&c)){}}
int main(void){
 for(unsigned delay=0;delay<100;delay++){
  N12Recovery s;N12Runtime r;Mock m={0};N12Bus b={&m,rd,wr};N12StockBatch batch;
  N12LcdOutput o;uint8_t d[8]={0};
  n12_runtime_init(&r);n12_rec_init_locked(&s,&r,2,20);
  assert(n12_rec_rearm_locked(&s,&r,&b,1,0));key(&r,0);
  assert(n12_qkeys_rx(&s.model,0x401,d,1,0,0,&batch));
  assert(n12_qkeys_rx(&s.model,0x433,d,8,0,0,&batch));
  assert(n12_adapter_host_info_policy(&s.model.core,1));
  assert(n12_qkeys_gesture_exclusive(&s.model,1000,5000));
  assert(n12_qkeys_pulse_enable(&s.model));
  sample(&s,&r,&b,4095,0);
  press(&s,&r,&b,2176,10);sample(&s,&r,&b,4095,1015);
  assert(n12_qkeys_gesture_take(&s.model).action==N12_G_ENTER);
  press(&s,&r,&b,969,1100);sample(&s,&r,&b,4095,1110);
  empty(&r);assert(s.model.pulse.phase==N12_PULSE_WAIT_HIGH);
  assert(!n12_qkeys_gesture_take(&s.model).action);
  /* A retained UART batch blocks the candidate before acknowledgement. */
  uint32_t t=1200+delay;
  fill(&r);N12StockBatch pending={0};uint8_t zero=0;
  n12_stock_message(&pending,0x12,&zero,1);
  n12_rec_submit_locked(&s,&r,&b,&pending,t);
  assert(s.pending.count&&!event(&s,&r,&b,t,&o));
  assert(s.model.pulse.phase==N12_PULSE_WAIT_HIGH);
  drain(&r);t+=10;
  assert(event(&s,&r,&b,t,&o)==1&&o.can_id==0x28f&&(o.can_data[4]&8));
  key(&r,0);empty(&r);
  assert(s.model.pulse.phase==N12_PULSE_HIGH&&s.model.pulse.since==t);
  assert(event(&s,&r,&b,t+199,&o)==1&&(o.can_data[4]&8));
  assert(event(&s,&r,&b,t+200+delay,&o)==1&&!(o.can_data[4]&8));
  assert(s.model.pulse.phase==N12_PULSE_GAP);
  uint32_t low=t+200+delay;
  assert(event(&s,&r,&b,low+99,&o)==1&&!(o.can_data[4]&8));
  assert(s.model.pulse.phase==N12_PULSE_GAP);
  assert(event(&s,&r,&b,low+100,&o)==1&&!(o.can_data[4]&8));
  assert(s.model.pulse.phase==N12_PULSE_IDLE);
  press(&s,&r,&b,969,low+110);sample(&s,&r,&b,4095,low+120);
  assert(s.model.pulse.phase==N12_PULSE_WAIT_HIGH);
  n12_rec_fault_locked(&s,&r,N12_REC_CAN);
  assert(!s.model.pulse.phase&&!s.model.pulse_enabled);
  assert(!event(&s,&r,&b,low+121,&o));
 }
 puts("Integrated INFO candidate: 100 delayed output, UART backpressure, neutral gap and fault cases");
}
