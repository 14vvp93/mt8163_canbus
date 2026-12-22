#include <assert.h>
#include <string.h>
#include "v0113_info_service.h"
static uint8_t sent[20];static unsigned calls;static int ok=1;
static int enqueue(const uint8_t *p){calls++;memcpy(sent,p,20);return ok;}
static void step(N12InfoService *s,uint8_t *r,uint32_t t,int mode,uint8_t d4,uint8_t d7){
 unsigned n=calls;assert(n12_info_service(s,mode,t,r,enqueue));assert(calls==n+1);
 assert(!memcmp(sent+11,(uint8_t[]){0x80,0,0,0,d4,0,0,d7},8));assert(sent[19]==0x5a);
}
int main(void){
 for(unsigned i=0;i<256;i++){
 N12InfoService s={0};uint8_t r[20]={0x8f,2,0,0,0,0,0,0,8,0,0,0x80,0,0,0,0,0,0,0,0x5a};r[15]=i;
 uint32_t t=UINT32_MAX-100;
 ok=0;step(&s,r,t,1,0x20,0);assert(!s.owner);
 ok=1;step(&s,r,t+20,1,0x20,0);assert(s.owner);
 s.pending=s.held=6;step(&s,r,t+20+N12_INFO_PERIOD,1,0x28,0x10);
 for(unsigned j=1;j<10;j++)step(&s,r,t+20+(j+1)*N12_INFO_PERIOD,1,0x28,0x10);
 s.held=0;step(&s,r,t+20+11*N12_INFO_PERIOD,1,0x20,0);
 step(&s,r,t+20+12*N12_INFO_PERIOD,1,0x20,0);
 s.pending=7;step(&s,r,t+20+13*N12_INFO_PERIOD,1,0x30,8);
 step(&s,r,t+20+14*N12_INFO_PERIOD,1,0x20,0);
 step(&s,r,t+21+14*N12_INFO_PERIOD,0,0xa0,0);assert(!s.owner);
 assert(r[15]==i);
 }
 return 0;
}
