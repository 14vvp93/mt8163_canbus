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
static void setup(N12Recovery *s,N12Runtime *r,N12Bus *b,uint32_t start){
 N12StockBatch batch;uint8_t d[8]={0};
 n12_runtime_init(r);n12_rec_init_locked(s,r,2,20);
 assert(n12_rec_rearm_locked(s,r,b,1,0));key(r,0);
 assert(n12_qkeys_rx(&s->model,0x401,d,1,start,start,&batch));
 assert(n12_qkeys_rx(&s->model,0x433,d,8,start,start,&batch));
 assert(n12_adapter_host_info_policy(&s->model.core,1));
 assert(n12_qkeys_gesture_exclusive(&s->model,1000,5000));
 assert(n12_qkeys_pulse_enable(&s->model));
 sample(s,r,b,4095,start);
 press(s,r,b,2176,start+10);sample(s,r,b,4095,start+1015);
 assert(n12_qkeys_gesture_take(&s->model).action==N12_G_ENTER);
 press(s,r,b,969,start+1100);sample(s,r,b,4095,start+1110);
 assert(s->model.pulse.phase==N12_PULSE_WAIT_HIGH);
}
int main(void){
 for(unsigned phase=0;phase<10;phase++)for(unsigned wrap=0;wrap<2;wrap++){
  N12Recovery s;N12Runtime r;Mock m={0};N12Bus b={&m,rd,wr};
  N12LcdOutput o;N12LcdFrames base={0};uint8_t aux[]={12,6,2};
  uint32_t start=wrap?UINT32_MAX-1200u:0;
  setup(&s,&r,&b,start);
  s.model.core.display.can.phase=(uint8_t)phase;
  unsigned high=0,low=0,other=0;uint32_t first=0;
  for(unsigned t=1120;t<=1700;t+=10){
   unsigned mask=n12_rec_event_locked(&s,&r,&b,&base,aux,start+t,1,0,0,&o);
   assert(!s.fault);
   if(!(mask&1))continue;
   if(o.can_id!=0x28f){other++;continue;}
   if(o.can_data[4]&8){if(!high)first=t;high++;assert(!low);}
   else if(high){if(!low)assert(t-first==200);low++;}
  }
  assert(high==2&&low>=2&&other>=15&&s.model.pulse.phase==N12_PULSE_IDLE);
  setup(&s,&r,&b,start);
  assert(n12_rec_service_locked(&s,&r,&b,start+1509)==N12_REC_READY);
  assert(n12_rec_service_locked(&s,&r,&b,start+1510)==N12_REC_BLOCKED);
  assert(s.fault==N12_REC_INFO&&!s.model.pulse_enabled);
  setup(&s,&r,&b,start);
  s.model.core.display.can.phase=7;
  assert(n12_rec_event_locked(&s,&r,&b,&base,aux,start+1120,1,0,0,&o)==1&&(o.can_data[4]&8));
  assert(n12_rec_service_locked(&s,&r,&b,start+1519)==N12_REC_READY);
  assert(n12_rec_service_locked(&s,&r,&b,start+1520)==N12_REC_BLOCKED);
  assert(s.fault==N12_REC_INFO&&!s.model.pulse_enabled);
 }
 puts("INFO natural phase cycle: 20 phase/wrap cases and 40 deadline cases");
}
