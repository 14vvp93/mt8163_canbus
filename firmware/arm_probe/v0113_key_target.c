#include "v0113_key_control.h"
#include "v0113_info_service.h"
#include "v0113_state.h"
#include "v0113_target_io.h"
extern int n12_key_hook_target(uint32_t,int);
extern volatile uint32_t n12_v0113_ticks;
static N12KeyControl keys;
static N12InfoService info;
static uint8_t enabled,qualified,text_owner;
static int trace_enqueue(const uint8_t *p){
 int result;
 /* After accepted 28F, group 290/291 and the qualified unchanged 292.
  * Rejected or unqualified records fall back to stock until next cycle. */
 if(keys.gesture.mode){
  text_owner=0;
  for(unsigned i=0;i<2;i++){
   const uint8_t *r=(const uint8_t *)N12_RAM(uint8_t,0x200004b4u+20u*i);
   if(n12_trip_text_record(r) && r[0]==0x90u+i &&
      n12_trip_text_tx(r,1,N12_STOCK_CAN)==1)text_owner|=(uint8_t)(1u<<i);
  }
  const uint8_t *r=(const uint8_t *)N12_RAM(uint8_t,0x200004dcu);
  if(n12_lcd_292_record(r) && N12_STOCK_CAN(r)==1)text_owner|=4u;
 }
 result=N12_STOCK_CAN(p);
 if(result!=1)text_owner=0;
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
 if(!enabled || !gate()){n12_key_control_stop(&keys,stock);stock(raw,marker);return;}
 uint8_t was=keys.gesture.mode;
 uint8_t action=n12_key_control_event(&keys,raw,marker,n12_v0113_ticks,1,media);
 if(was && (raw==0x12 || raw==0x13)){
  uint8_t held=raw==0x12?7:6;
  if(marker && keys.raw==raw && !info.held){info.held=held;if(!info.pending)info.pending=held;}
  if(!marker && info.held==held)info.held=0;
 }else n12_info_request(&info,action);
}
int n12_key_target_start(int authorized){
 if(!N12_FUNCTIONAL_TRIAL || !authorized || enabled)return 0;
 qualified=1;
 if(!gate() || *N12_RAM(uint8_t,0x200003d2u)){qualified=0;return 0;}
 n12_key_control_stop(&keys,stock);
 n12_key_control_tick(&keys,n12_v0113_ticks,1,stock);
 if(!n12_key_hook_target((uint32_t)(uintptr_t)callback,1)){qualified=0;return 0;}
 enabled=1;return 1;
}
int n12_key_target_stop(void){
 qualified=text_owner=0;
 n12_info_stop(&info);
 short_mode_pending=0;
 n12_key_control_stop(&keys,stock);
 if(!enabled)return 1;
 if(!n12_key_hook_target((uint32_t)(uintptr_t)callback,0))return 0;
 enabled=0;return 1;
}
/* Isolated radio-presence hypothesis; no changes to other CAN IDs. */
extern int n12_v0113_radio_fresh(void);
static uint32_t radio_due;
static uint8_t radio_active;
static void radio_service(uint32_t now,int ready){
 if(!ready){radio_active=0;return;}
 if(radio_active && (int32_t)(now-radio_due)<0)return;
 static const uint8_t record[20]={0x0c,5,0,0,0,0,0,0,3,0,0,0x11,2,0};
 radio_active=1;
 radio_due=now+(N12_STOCK_CAN(record)==1?620u:20u);
}
void n12_key_autonomous_service(void){
 if(!N12_FUNCTIONAL_TRIAL)return;
 radio_service(n12_v0113_ticks,n12_v0113_radio_fresh() && !*N12_RAM(uint8_t,0x200003b6u));
 if(!enabled){(void)n12_key_target_start(1);return;}
 if(!gate()){(void)n12_key_target_stop();return;}
 (void)n12_key_control_tick(&keys,n12_v0113_ticks,1,stock);
 if(!keys.raw)info.held=0;
 if(keys.gesture.mode && !info.running && !text_owner){
  for(unsigned i=0;i<2;i++){
   const uint8_t *r=(const uint8_t *)N12_RAM(uint8_t,0x200004b4u+20u*i);
   if(n12_trip_text_tx(r,1,N12_STOCK_CAN)==1)text_owner|=1u<<i;
  }
  info.due=n12_v0113_ticks+400u;
  info.running=1;
 }
 if(!n12_info_service(&info,keys.gesture.mode,n12_v0113_ticks,
    (const uint8_t *)N12_RAM(uint8_t,0x200004a0u),trace_enqueue))
  n12_key_control_stop(&keys,stock);
 if(!info.owner || !keys.gesture.mode)text_owner=0;
 short_mode_service();
}
int n12_key_tx_bridge(const uint8_t *record){
 N12CanEnqueue enqueue=N12_STOCK_CAN;
 /* Stock scheduler still owns every non-LCD record. A qualified 28F is
  * consumed locally only after its foreground enqueue was accepted. */
 if(N12_FUNCTIONAL_TRIAL && enabled && gate() &&
    record==(const uint8_t *)N12_RAM(uint8_t,0x200004a0u) && n12_info_record(record,20)){
  if(info.owner)return 1;
  if(record[11]==0x80 && !(record[15]&0x18u)){
   uint8_t copy[20];for(unsigned i=0;i<20;i++)copy[i]=record[i];
   copy[15]=0xa0;copy[18]=0;return enqueue(copy);
  }
  return enqueue(record);
 }
 if(N12_FUNCTIONAL_TRIAL && enabled && gate() && keys.gesture.mode && record &&
    (record[0]==0x90 || record[0]==0x91) &&
    record==(const uint8_t *)N12_RAM(uint8_t,0x200004b4u+20u*(record[0]-0x90u)))
  return (info.owner && n12_trip_text_record(record) &&
          (text_owner&(1u<<(record[0]-0x90u))))?1:n12_trip_text_tx(record,1,enqueue);
 if(N12_FUNCTIONAL_TRIAL && enabled && gate() && keys.gesture.mode && info.owner &&
    (text_owner&4u) && record==(const uint8_t *)N12_RAM(uint8_t,0x200004dcu) &&
    n12_lcd_292_record(record))return 1;
 return enqueue(record);
}
