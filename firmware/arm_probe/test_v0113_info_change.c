#include <assert.h>
#include <string.h>
#include "v0113_key_tx.h"
static uint8_t sent[20];
static int ok;
static int enqueue(const uint8_t *p){memcpy(sent,p,20);return ok;}
int main(void){
 for(unsigned initial=0;initial<2;initial++){
  N12KeyControl k={0};k.gesture.mode=1;
  uint8_t record[20]={0x8f,2,0,0,0,0,0,0,8,0,0,0x80};
  record[15]=(uint8_t)(initial*128+0x10);record[18]=7;
  uint8_t original[20];memcpy(original,record,20);
  uint8_t idle=(uint8_t)(initial*128+0x30),high=(uint8_t)((idle^128)|8);
  ok=1;assert(n12_info_control_tx(&k,record,1,0,enqueue)&&sent[15]==idle);
  for(unsigned j=0;j<2;j++){
   k.pulse=1;k.accepted=0;ok=0;
   for(unsigned i=0;i<3;i++)assert(!n12_info_control_tx(&k,record,1,10+i,enqueue)&&sent[15]==high&&!k.accepted);
   assert(k.change==(uint8_t)((idle&128)|1));
   ok=1;assert(n12_info_control_tx(&k,record,1,20,enqueue)&&sent[15]==high&&k.accepted);
   assert(k.change==(uint8_t)((high&128)|1));
   assert(n12_info_control_tx(&k,record,1,21,enqueue)&&sent[15]==high&&k.pulse_since==20);
   k.pulse=0;k.gap=1;k.accepted=0;ok=0;
   assert(!n12_info_control_tx(&k,record,1,220,enqueue)&&sent[15]==idle&&!k.accepted);
   assert(k.change==(uint8_t)((high&128)|1));
   ok=1;assert(n12_info_control_tx(&k,record,1,221,enqueue)&&sent[15]==idle&&k.accepted);
   assert(n12_info_control_tx(&k,record,1,222,enqueue)&&sent[15]==idle&&k.pulse_since==221);
   k.gap=0;k.accepted=0;
  }
  assert(!memcmp(record,original,20));
  k.gesture.mode=0;assert(n12_info_control_tx(&k,record,1,500,enqueue)&&!memcmp(sent,record,20));
  k.gesture.mode=1;k.pulse=1;k.accepted=0;record[15]|=8;
  uint8_t last=k.change;
  assert(n12_info_control_tx(&k,record,1,600,enqueue)&&!memcmp(sent,record,20)&&!k.accepted&&k.change==last);
  assert(n12_info_control_tx(&k,record,0,601,enqueue)&&!memcmp(sent,record,20)&&!k.accepted);
 }
 return 0;
}
