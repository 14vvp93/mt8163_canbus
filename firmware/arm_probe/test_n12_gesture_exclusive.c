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
int main(void){
 N12Recovery s;N12Runtime r;Mock m={0};N12Bus b={&m,rd,wr};N12StockBatch batch;
 uint8_t d[8]={0};
 n12_runtime_init(&r);n12_rec_init_locked(&s,&r,2,20);
 assert(n12_rec_rearm_locked(&s,&r,&b,1,0));key(&r,0);
 assert(!n12_qkeys_gesture_exclusive(&s.model,1000,5000));
 assert(n12_qkeys_rx(&s.model,0x401,d,1,0,0,&batch));
 assert(n12_qkeys_rx(&s.model,0x433,d,8,0,0,&batch));
 assert(n12_adapter_host_info_policy(&s.model.core,1));
 assert(n12_qkeys_gesture_exclusive(&s.model,1000,5000));
 sample(&s,&r,&b,4095,0);
 press(&s,&r,&b,2176,10);sample(&s,&r,&b,4095,100);
 key(&r,0x11);key(&r,0);empty(&r);
 press(&s,&r,&b,2176,200);sample(&s,&r,&b,4095,1205);
 empty(&r);assert(n12_qkeys_gesture_take(&s.model).action==N12_G_ENTER);
 press(&s,&r,&b,969,1300);sample(&s,&r,&b,4095,1400);
 empty(&r);assert(n12_qkeys_gesture_take(&s.model).action==N12_G_NEXT);
 assert(!s.model.core.display.lcd.info.duration);
 n12_rec_fault_locked(&s,&r,N12_REC_CAN);
 assert(!s.model.gesture_exclusive&&!s.model.gesture_hold);
 puts("Exclusive gesture candidate: media pair, INFO isolation and fault passed");
}
