#include "n12_recovery.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 for(unsigned local=0;local<2;local++)for(unsigned delay=0;delay<256;delay++){
  N12QualifiedKeys s;
  n12_qkeys_init(&s,2);n12_qkeys_qualify(&s,0);
  s.core.stock.state.seen401=1;s.core.stock.state.seen433=1;
  assert(n12_adapter_host_info_policy(&s.core,1));
  assert(n12_qkeys_gesture_exclusive(&s,1000,5000));
  if(local)assert(n12_qkeys_local_enable(&s));
  else assert(n12_qkeys_pulse_enable(&s));
  uint32_t t=UINT32_MAX-500u+delay;
  assert(!n12_qkeys_gesture_tick(&s,t).action);
  s.keys.held[1]=0x11;
  assert(!n12_qkeys_gesture_tick(&s,t+1).action);
  s.keys.held[1]=0;
  assert(n12_qkeys_gesture_tick(&s,t+1001).action==(local?0:N12_G_ENTER));
  for(unsigned j=0;j<100;j++)assert(!n12_qkeys_gesture_tick(&s,t+1002+j).action);
  if(!local)assert(n12_qkeys_gesture_take(&s).action==N12_G_ENTER);
  else assert(s.local.active);
  s.keys.held[1]=0x13;
  assert(!n12_qkeys_gesture_tick(&s,t+1200).action);
  s.keys.held[1]=0;
  assert(n12_qkeys_gesture_tick(&s,t+1201).action==(local?0:N12_G_NEXT));
  for(unsigned j=0;j<100;j++)assert(!n12_qkeys_gesture_tick(&s,t+1202+j).action);
  if(local)assert(s.local.page.mode==1);
  else assert(n12_qkeys_gesture_take(&s).action==N12_G_NEXT);
  s.core.stock.state.mode_ec=128;
  assert(!n12_qkeys_gesture_tick(&s,t+1400).action&&!s.local.active&&!s.gesture_action.action);
 }
 puts("Gesture edge routing: 512 sessions, retained diagnostics never replayed");
}
