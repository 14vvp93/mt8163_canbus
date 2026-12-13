#include "n12_info_pulse.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 for(unsigned delay=0;delay<1000;delay++){
  N12InfoPulse p={0};uint32_t t=UINT32_MAX-50;
  assert(n12_pulse_request(&p,t)&&!n12_pulse_request(&p,t));
  t+=delay;assert(n12_pulse_level(&p,t));
  n12_pulse_ack(&p,t,1);
  assert(n12_pulse_level(&p,t+199));
  assert(!n12_pulse_level(&p,t+200)&&!n12_pulse_request(&p,t+200));
  t+=200+delay;assert(!n12_pulse_level(&p,t));
  n12_pulse_ack(&p,t,0);
  assert(!n12_pulse_level(&p,t+99)&&!n12_pulse_request(&p,t+99));
  assert(!n12_pulse_level(&p,t+100)&&n12_pulse_request(&p,t+100));
  n12_pulse_cancel(&p);assert(!p.phase);
  assert(p.stats.accepted==2&&p.stats.completed==1&&p.stats.busy==3&&p.stats.canceled==1&&!p.stats.expired);
  n12_pulse_cancel(&p);assert(p.stats.canceled==1);
  assert(n12_pulse_request(&p,t+101));
  assert(n12_pulse_overdue(&p,t+501));
  n12_pulse_expire(&p);n12_pulse_cancel(&p);
  assert(p.stats.accepted==3&&p.stats.completed==1&&p.stats.canceled==1&&p.stats.expired==1);
  n12_pulse_reset(&p);assert(!p.phase&&!p.stats.accepted&&!p.stats.busy&&!p.stats.completed&&!p.stats.canceled&&!p.stats.expired);
 }
 for(unsigned delay=0;delay<300;delay++){
  N12InfoPulse p={0};uint32_t start=UINT32_MAX-100u;
  assert(n12_pulse_request_kind(&p,start,1));
  assert(!n12_pulse_request(&p,start+1)&&p.long_hold);
  uint32_t high=start+delay;
  assert(!n12_pulse_overdue(&p,high)&&n12_pulse_level(&p,high));
  n12_pulse_ack(&p,high,1);
  assert(n12_pulse_level(&p,high+1499)&&!n12_pulse_overdue(&p,high+1499));
  assert(!n12_pulse_level(&p,high+1500));
  assert(!n12_pulse_overdue(&p,high+1500+delay));
  n12_pulse_ack(&p,high+1500+delay,0);
  assert(p.stats.completed==1&&!n12_pulse_level(&p,high+1600+delay));
  assert(n12_pulse_request(&p,high+1600+delay)&&!p.long_hold);
  n12_pulse_cancel(&p);
  assert(n12_pulse_request_kind(&p,high,1));
  n12_pulse_ack(&p,high,1);
  assert(!n12_pulse_overdue(&p,high+1799)&&n12_pulse_overdue(&p,high+1800));
  n12_pulse_expire(&p);assert(!p.long_hold&&p.stats.expired==1);
 }
 puts("INFO pulse: 1000 delivery delays, wrap, neutral gap and busy rejection passed");
}
