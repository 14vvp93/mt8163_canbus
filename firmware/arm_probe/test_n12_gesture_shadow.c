#include "n12_recovery.h"
#include <assert.h>
#include <stdio.h>
typedef struct {uint32_t ctrl;} Mock;
static uint32_t rd(void *p,uintptr_t a){assert(a==N12_UART_BASE+0xc);return ((Mock*)p)->ctrl;}
static void wr(void *p,uintptr_t a,uint32_t v){assert(a==N12_UART_BASE+0xc);((Mock*)p)->ctrl=v;}
static void drain(N12Runtime *r){uint8_t c;while(N12ByteQueue_pop(&r->tx,&c)){}}
static void sample(N12Recovery *s,N12Runtime *r,N12Bus *b,unsigned value,uint32_t t){
 assert(n12_rec_adc_locked(s,r,b,4,(uint16_t)value,t));drain(r);
}
int main(void){
 N12Recovery s;N12Runtime r;Mock m={0};N12Bus b={&m,rd,wr};
 n12_runtime_init(&r);n12_rec_init_locked(&s,&r,2,20);
 assert(n12_rec_rearm_locked(&s,&r,&b,1,0));drain(&r);
 uint8_t d[8]={0};N12StockBatch batch;
 assert(n12_qkeys_rx(&s.model,0x401,d,1,0,0,&batch));
 assert(n12_qkeys_rx(&s.model,0x433,d,8,0,0,&batch));
 assert(n12_adapter_host_info_policy(&s.model.core,1));
 assert(n12_qkeys_gesture_bk_config(&s.model,1000,5000));
 sample(&s,&r,&b,4095,0);
 for(unsigned i=0;i<6;i++)sample(&s,&r,&b,2176,10+i);
 assert(s.model.keys.active==0x11);
 assert(!n12_qkeys_gesture_take(&s.model).action);
 sample(&s,&r,&b,2176,1015);
 sample(&s,&r,&b,4095,1016);
 assert(n12_qkeys_gesture_take(&s.model).action==N12_G_ENTER);
 assert(!s.model.keys.active&&!s.model.core.display.lcd.info.duration);
 assert(!n12_qkeys_gesture_take(&s.model).action);
 N12LcdFrames base={0};N12LcdOutput out;uint8_t aux[]={12,6,2};
 n12_rec_event_locked(&s,&r,&b,&base,aux,6016,1,0,0,&out);
 assert(n12_qkeys_gesture_take(&s.model).action==N12_G_EXIT);
 /* Inject qualified levels to test policy routing independently of ADC calibration. */
 s.model.keys.held[1]=0x11;n12_qkeys_gesture_tick(&s.model,7000);
 s.model.keys.held[1]=0;assert(n12_qkeys_gesture_tick(&s.model,8000).action==N12_G_ENTER);
 s.model.keys.held[1]=0x13;n12_qkeys_gesture_tick(&s.model,8100);
 s.model.keys.held[1]=0;assert(n12_qkeys_gesture_tick(&s.model,8200).action==N12_G_NEXT);
 s.model.keys.held[1]=0x12;n12_qkeys_gesture_tick(&s.model,8300);
 s.model.keys.held[1]=0;assert(n12_qkeys_gesture_tick(&s.model,9300).action==N12_G_CLOCK_LONG);
 s.model.keys.held[1]=0x13;n12_qkeys_gesture_tick(&s.model,9400);
 s.model.keys.held[1]=0;assert(n12_qkeys_gesture_tick(&s.model,10400).action==N12_G_RESET);
 assert(!s.model.core.display.lcd.info.duration);
 n12_rec_fault_locked(&s,&r,N12_REC_CAN);
 assert(!s.model.gesture_bk_policy);
 assert(!s.model.gesture_hold&&!n12_qkeys_gesture_take(&s.model).action);
 puts("Gesture shadow: qualified ADC, unchanged key level, timeout and fault passed");
}
