#include "v0113_key_control.h"
#include "v0113_info_service.h"
#include "v0113_state.h"
#include "v0113_target_io.h"
extern int n12_key_hook_target(uint32_t,int);
extern volatile uint32_t n12_v0113_ticks;
static N12KeyControl keys;
static N12InfoService info;
static uint8_t enabled,qualified,seeded,change_xor,text_owner;
/* SWD-readable trial counters; no extra CAN or UART traffic. */
volatile uint32_t n12_key_diag[8];
uint8_t n12_info_trace[2][8];
static int trace_enqueue(const uint8_t *p){
 /* A release now has the same bytes as idle; classify before service
  * commits its accepted high/low state. */
 int phase=(p[15]&8u)!=0 || info.high;
 if(phase)n12_key_diag[5]++;
 int result=N12_STOCK_CAN(p);
 if(phase){
  n12_key_diag[result==1?6:7]++;
  if(result==1)for(unsigned i=0;i<8;i++)n12_info_trace[(p[15]&8u)!=0][i]=p[11+i];
 }
 /* After each accepted 28F, schedule the two text records once. A rejected
  * or unqualified text record falls back to stock until next cycle. */
 if(result==1 && keys.gesture.mode){
  text_owner=0;
  for(unsigned i=0;i<2;i++){
   const uint8_t *r=(const uint8_t *)N12_RAM(uint8_t,0x200004b4u+20u*i);
   if(n12_trip_text_record(r) && r[0]==0x90u+i &&
      n12_trip_text_tx(r,1,N12_STOCK_CAN)==1)text_owner|=(uint8_t)(1u<<i);
  }
 }
 return result;
}
/* Functional trial enables only source-qualified paths. Do not install. */
#ifndef N12_FUNCTIONAL_TRIAL
#define N12_FUNCTIONAL_TRIAL 0
#endif
static void stock(uint8_t raw,uint8_t marker){
 N12_STOCK_KEY(raw,marker);
}
static int gate(void){
 /* Isolated bench trial: retain stock CF latch, remove unproven
  * recurring 401 requirement. All TX and gesture guards remain. */
 return qualified && *N12_RAM(uint8_t,0x200003cfu);
}
/* A short MODE must not go through stock 6f34 with its INFO gate set.
 * Defer a single press/release pair to the foreground UART owner. */
static uint8_t short_mode_pending;
static uint32_t short_mode_since;
static void media(uint8_t raw,uint8_t marker){
 if(raw==0x11){if(marker==1&&!short_mode_pending){short_mode_pending=1;short_mode_since=n12_v0113_ticks;}return;}
 stock(raw,marker);
}
static void short_mode_service(void){
 if(!short_mode_pending)return;
 if((uint32_t)(n12_v0113_ticks-short_mode_since)>=400u){short_mode_pending=0;return;}
 volatile uint8_t *mode=N12_RAM(uint8_t,0x20000504u);
 if(*mode!=2 || *N12_RAM(uint8_t,0x200003b6u)){short_mode_pending=0;return;}
 /* Two six-byte stock FC records plus their ring size prefixes. */
 volatile N12V0113TxView *q=N12_RAM(N12V0113TxView,0x20000cfcu);
 unsigned rd=q->read,wr=q->write;
 if(q->backing!=0x20001008u || q->capacity!=256u || rd>=256u || wr>=256u){short_mode_pending=0;return;}
 if(((rd-wr-1u)&255u)<16u)return;
 int (*send)(uint8_t,const uint8_t *,unsigned)=N12_STOCK_SEND;
 uint8_t key=0x11;
 if(!send(0x12,&key,1))return;
 key=0;
 (void)send(0x12,&key,1);
 short_mode_pending=0;
}
static void callback(uint8_t raw,uint8_t marker){
 if(marker==1 && raw>=0x11 && raw<=0x13)n12_key_diag[raw-0x11]++;
 if(!enabled || !gate())n12_key_diag[3]++;
 if(!enabled || !gate()){n12_key_control_stop(&keys,stock);stock(raw,marker);return;}
 n12_info_request(&info,n12_key_control_event(&keys,raw,marker,n12_v0113_ticks,1,media));
}
int n12_key_target_start(int authorized){
 if(!N12_FUNCTIONAL_TRIAL || !authorized || enabled)return 0;
 qualified=1;
 if(!gate() || *N12_RAM(uint8_t,0x200003d2u)){qualified=0;return 0;}
 n12_key_control_stop(&keys,stock);
 n12_key_control_tick(&keys,n12_v0113_ticks,1,stock);
 if(!n12_key_hook_target((uint32_t)(uintptr_t)callback,1)){qualified=0;return 0;}
 enabled=1;n12_key_diag[4]++;return 1;
}
int n12_key_target_stop(void){
 qualified=seeded=change_xor=text_owner=0;
 n12_info_stop(&info);
 short_mode_pending=0;
 n12_key_control_stop(&keys,stock);
 if(!enabled)return 1;
 if(!n12_key_hook_target((uint32_t)(uintptr_t)callback,0))return 0;
 enabled=0;return 1;
}
void n12_key_autonomous_service(void){
 if(!N12_FUNCTIONAL_TRIAL)return;
 if(!enabled){(void)n12_key_target_start(1);return;}
 if(!gate()){(void)n12_key_target_stop();return;}
 (void)n12_key_control_tick(&keys,n12_v0113_ticks,1,stock);
 if(!n12_info_service(&info,keys.gesture.mode,n12_v0113_ticks,
    (const uint8_t *)N12_RAM(uint8_t,0x200004a0u),trace_enqueue))
  n12_key_control_stop(&keys,stock);
 if(!info.owner || !keys.gesture.mode)text_owner=0;
 short_mode_service();
}
int n12_key_tx_bridge(const uint8_t *record){
 N12CanEnqueue enqueue=N12_STOCK_CAN;
 /* Stock scheduler still owns every other CAN record. A qualified 28F is
  * consumed locally only after its foreground enqueue was accepted. */
 if(N12_FUNCTIONAL_TRIAL && enabled && gate() &&
    record==(const uint8_t *)N12_RAM(uint8_t,0x200004a0u) && n12_info_record(record,20)){
  if(info.owner)return 1;
  /* Start at A0 on the first neutral stock frame, retaining subsequent
   * stock CHANGE edges and every unrelated display/button field. */
  if(!seeded && (record[15]&0x18u))return enqueue(record);
  uint8_t mask=seeded?change_xor:(record[15]&0x80u)^0x80u;
  uint8_t copy[20];
  for(unsigned i=0;i<20;i++)copy[i]=record[i];
  copy[15]=(record[15]^mask)|0x20u;
  copy[18]=(record[18]&0xf8u)|n12_info_clock(record[18]);
  int result=enqueue(copy);
  if(result==1){seeded=1;change_xor=mask;}
  return result;
 }
 if(N12_FUNCTIONAL_TRIAL && enabled && gate() && keys.gesture.mode && record &&
    (record[0]==0x90 || record[0]==0x91) &&
    record==(const uint8_t *)N12_RAM(uint8_t,0x200004b4u+20u*(record[0]-0x90u)))
  return (info.owner && n12_trip_text_record(record) &&
          (text_owner&(1u<<(record[0]-0x90u))))?1:n12_trip_text_tx(record,1,enqueue);
 return enqueue(record);
}
