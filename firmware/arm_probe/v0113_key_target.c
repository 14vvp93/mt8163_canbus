#include "v0113_key_control.h"
extern int n12_key_hook_target(uint32_t,int);
extern volatile uint32_t n12_v0113_ticks;
static N12KeyControl keys;
static uint8_t enabled,qualified,pulse_owned;
/* Trial only: shared stock INFO ownership is not exclusive. */
#define N12_INFO_OWNERSHIP_VERIFIED 0
static int info_busy(void){
 return (*(volatile uint8_t *)0x200004afu & 8u)!=0 ||
 *(volatile uint8_t *)0x200003d1u !=0 ||
 *(volatile uint8_t *)0x200003d2u !=0;
}
static void stock(uint8_t raw,uint8_t marker){
 ((void (*)(uint8_t,uint8_t))0x08006f35u)(raw,marker);
}
static int gate(void){
 return qualified && *(volatile uint8_t *)0x200003cfu &&
 !*(volatile uint8_t *)0x200003d0u;
}
static void pulse(int level){
 if(level && !pulse_owned){
  if(info_busy()){keys.pulse=0;return;}
  stock(0x11,1);pulse_owned=1;
 }
 else if(!level && pulse_owned){
  /* Never synthesize a stock release after the route changes. */
  if(gate() && *(volatile uint8_t *)0x200003d1u==0x11u &&
     *(volatile uint8_t *)0x200003d2u==1u)stock(0x11,0);
  pulse_owned=0;
 }
}
static void callback(uint8_t raw,uint8_t marker){
 if(!enabled){stock(raw,marker);return;}
 if(pulse_owned){pulse(0);keys.pulse=0;}
 n12_key_control_event(&keys,raw,marker,n12_v0113_ticks,gate(),stock);
}
int n12_key_target_start(int authorized){
 if(!N12_INFO_OWNERSHIP_VERIFIED || !authorized || enabled)return 0;
 qualified=1;
 if(!gate() || info_busy()){qualified=0;return 0;}
 n12_key_control_stop(&keys,stock);
 if(!n12_key_hook_target((uint32_t)(uintptr_t)callback,1)){qualified=0;return 0;}
 enabled=1;return 1;
}
int n12_key_target_stop(void){
 pulse(0);
 qualified=0;
 n12_key_control_stop(&keys,stock);
 if(!enabled)return 1;
 if(!n12_key_hook_target((uint32_t)(uintptr_t)callback,0))return 0;
 enabled=0;return 1;
}
void n12_key_target_service(int authorized){
 if(!enabled)return;
 if(!authorized || !gate()){(void)n12_key_target_stop();return;}
 pulse(n12_key_control_tick(&keys,n12_v0113_ticks,1,stock));
}
