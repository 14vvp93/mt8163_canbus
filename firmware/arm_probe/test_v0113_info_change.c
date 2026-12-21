#include <assert.h>
#include <string.h>
#include "v0113_key_tx.h"
static uint8_t sent[20];
static int ok;
static int enqueue(const uint8_t *p){memcpy(sent,p,20);return ok;}
static void payload(uint8_t d4){
 assert(!memcmp(sent+11,(uint8_t[]){0x80,0,0,0,d4,0,0,0},8));
}
int main(void){
 for(unsigned initial=0;initial<256;initial++){
  N12KeyControl k={0};k.gesture.mode=1;
  uint8_t record[20]={0x8f,2,0,0,0,0,0,0,8,0,0,0xc1,1,2,3,0,5,6,7};
  record[15]=(uint8_t)initial;record[19]=0x5a;
  uint8_t original[20];memcpy(original,record,20);
  ok=1;assert(n12_info_control_tx(&k,record,1,0,enqueue));payload(0x20);
  for(unsigned j=0;j<2;j++){
   k.pulse=1;k.accepted=0;ok=0;
   assert(!n12_info_control_tx(&k,record,1,10,enqueue)&&!k.accepted);payload(0xa8);
   ok=1;assert(n12_info_control_tx(&k,record,1,20,enqueue)&&k.accepted);payload(0xa8);
   assert(n12_info_control_tx(&k,record,1,21,enqueue)&&k.pulse_since==20);
   k.pulse=0;k.gap=1;k.accepted=0;ok=0;
   assert(!n12_info_control_tx(&k,record,1,220,enqueue)&&!k.accepted);payload(0xa0);
   ok=1;assert(n12_info_control_tx(&k,record,1,221,enqueue)&&k.accepted);payload(0xa0);
   k.gap=0;k.accepted=0;
   assert(n12_info_control_tx(&k,record,1,500,enqueue));payload(0x20);assert(sent[19]==0x5a);
  }
  assert(!memcmp(record,original,20));
  k.gesture.mode=0;assert(n12_info_control_tx(&k,record,1,500,enqueue)&&!memcmp(sent,record,20));
  k.gesture.mode=1;k.pulse=1;k.accepted=0;
  assert(n12_info_control_tx(&k,record,0,601,enqueue)&&!memcmp(sent,record,20)&&!k.accepted);
 }
 return 0;
}
