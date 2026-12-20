#include "v0113_key_control.h"
#include "v0113_key_tx.h"
extern int n12_key_hook_target(uint32_t,int);
extern volatile uint32_t n12_v0113_ticks;
static N12KeyControl keys;
static uint8_t enabled,qualified;
/* Hardware qualification is mandatory before autonomous activation. */
#define N12_AUTONOMOUS_VERIFIED 0
static void stock(uint8_t raw,uint8_t marker){
 ((void (*)(uint8_t,uint8_t))0x08006f35u)(raw,marker);
}
static int gate(void){
 return qualified && *(volatile uint8_t *)0x200003cfu &&
 !*(volatile uint8_t *)0x200003d0u;
}
static void callback(uint8_t raw,uint8_t marker){
 if(!enabled){stock(raw,marker);return;}
 n12_key_control_event(&keys,raw,marker,n12_v0113_ticks,gate(),stock);
}
int n12_key_target_start(int authorized){
 if(!N12_AUTONOMOUS_VERIFIED || !authorized || enabled)return 0;
 qualified=1;
 if(!gate() || *(volatile uint8_t *)0x200003d2u){qualified=0;return 0;}
 n12_key_control_stop(&keys,stock);
 (void)n12_key_control_tick(&keys,n12_v0113_ticks,1,stock);
 if(!n12_key_hook_target((uint32_t)(uintptr_t)callback,1)){qualified=0;return 0;}
 enabled=1;return 1;
}
int n12_key_target_stop(void){
 qualified=0;
 n12_key_control_stop(&keys,stock);
 if(!enabled)return 1;
 if(!n12_key_hook_target((uint32_t)(uintptr_t)callback,0))return 0;
 enabled=0;return 1;
}
void n12_key_autonomous_service(void){
 if(!N12_AUTONOMOUS_VERIFIED)return;
 if(!enabled){(void)n12_key_target_start(1);return;}
 if(!gate()){(void)n12_key_target_stop();return;}
 (void)n12_key_control_tick(&keys,n12_v0113_ticks,1,stock);
}
int n12_key_tx_bridge(const uint8_t *record){
 N12CanEnqueue enqueue=(N12CanEnqueue)0x08004bddu;
 int active=N12_AUTONOMOUS_VERIFIED && enabled && gate() &&
 record==(const uint8_t *)0x200004a0u;
 return n12_info_tx(record,active,keys.pulse,enqueue);
}
