#include <assert.h>
#include <string.h>
#include "v0113_info_service.h"
static uint8_t sent[20];
static unsigned calls;
static uint8_t format=3;
static int ok;
static int enqueue(const uint8_t *p){calls++;memcpy(sent,p,20);return ok;}
static void payload(uint8_t d4){
 assert(!memcmp(sent+11,(uint8_t[]){0x80,0,0,0,d4,0,0,format},8));
 assert(sent[19]==0x5a);
}
static void step(N12InfoService *s,uint8_t *r,uint32_t t,uint8_t expected){
 unsigned before=calls;assert(n12_info_service(s,1,t,r,enqueue));
 assert(calls==before+1);payload(expected);
}
int main(void){
 assert(n12_info_clock(0)==3 && n12_info_clock(2)==3 && n12_info_clock(4)==5 && n12_info_clock(6)==3);
 for(unsigned initial=0;initial<256;initial++){
  format=(initial&1)?5:3;
  N12InfoService s={0};
  uint8_t record[20]={0x8f,2,0,0,0,0,0,0,8,0,0,0xc1,1,2,3,0,5,6,7,0x5a};
  record[15]=(uint8_t)initial;record[18]=(initial&1)?4:7;
  uint8_t original[20];memcpy(original,record,20);
  uint32_t t=UINT32_MAX-100u;
  ok=0;step(&s,record,t,0xa0);assert(!s.owner);
  ok=1;step(&s,record,t+20,0xa0);assert(s.owner);
  n12_info_request(&s,N12_G_NEXT);
  unsigned before=calls;
  assert(n12_info_service(&s,1,t+119,record,enqueue)&&calls==before);
  ok=0;step(&s,record,t+120,0x28);assert(!s.high&&s.remaining==1);
  assert(n12_info_service(&s,1,t+121,record,enqueue)&&calls==before+1);
  ok=1;step(&s,record,t+140,0x28);assert(s.high&&s.remaining==1);
  n12_info_request(&s,N12_G_RESET);
  step(&s,record,t+240,0x28);step(&s,record,t+340,0x28);
  ok=0;step(&s,record,t+440,0xa0);assert(s.high);
  ok=1;step(&s,record,t+460,0xa0);assert(!s.high);
  step(&s,record,t+560,0xa0);
  for(unsigned i=0;i<10;i++)step(&s,record,t+660+i*100,0x28);
  step(&s,record,t+1660,0xa0);
  step(&s,record,t+1760,0xa0);
  assert(!memcmp(record,original,20));
  n12_info_request(&s,N12_G_NEXT);step(&s,record,t+1860,0x28);
  /* Exit before scheduled release, even when the first attempt fails. */
  ok=0;assert(n12_info_service(&s,0,t+1861,record,enqueue));payload(0xa0);assert(s.owner);
  ok=1;assert(n12_info_service(&s,0,t+1881,record,enqueue));payload(0xa0);assert(!s.owner);
  before=calls;assert(n12_info_service(&s,0,t+3000,record,enqueue)&&calls==before);
  /* Failed initial neutral cannot acquire ownership or send a press. */
  ok=0;n12_info_request(&s,N12_G_NEXT);
  step(&s,record,4000,0xa0);assert(!s.owner);
  assert(!n12_info_service(&s,1,4500,record,enqueue));assert(!s.owner&&!s.pending);
  /* Failed press deadline drops the queued action without replay. */
  ok=1;step(&s,record,5000,0xa0);
  n12_info_request(&s,N12_G_NEXT);ok=0;step(&s,record,5100,0x28);
  assert(!n12_info_service(&s,1,5600,record,enqueue));assert(!s.owner&&!s.high);
  /* A partial reset with queue starvation gets a neutral, not another high. */
  ok=1;step(&s,record,6000,0xa0);
  n12_info_request(&s,N12_G_RESET);step(&s,record,6100,0x28);
  ok=0;step(&s,record,6200,0x28);
  ok=1;step(&s,record,6700,0xa0);assert(!s.high&&!s.remaining);
  /* Malformed metadata never enters the stock queue. */
  record[8]=7;before=calls;
  assert(!n12_info_service(&s,1,7250,record,enqueue)&&calls==before&&!s.owner);
 }
 return 0;
}
