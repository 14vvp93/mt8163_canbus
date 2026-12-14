#include "n12_local_clock.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 const uint8_t masks[14]={4,0,0,6,31,14,0,0,0,0,0,0,24,0};
 for(unsigned x=0;x<256;x++){
  N12LcdFrames f,g;
  memset(&f,x,sizeof f);g=f;
  n12_numeric_clear(f.indicators);
  for(unsigned i=0;i<14;i++)assert(f.indicators[i]==(uint8_t)(x&~masks[i]));
  assert(!memcmp(f.segments,g.segments,14));
  for(unsigned h=0;h<24;h++)for(unsigned m=0;m<60;m++){
   N12LocalClock c={0,(uint8_t)h,(uint8_t)m,1};
   f=g;assert(n12_clock_render(&f,&c,0,0,4));
   N12LcdFrames a=f;
   f=g;assert(n12_clock_render(&f,&c,0,0,5));
   a.indicators[3]|=4;
   assert(!memcmp(&a,&f,sizeof f));
  }
 }
 puts("Shared numeric renderer: 368640 clock/base patterns and mask ownership");
}
