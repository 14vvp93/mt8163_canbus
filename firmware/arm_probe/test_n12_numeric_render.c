#include "n12_numeric_render.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 const uint8_t sm[14]={24,24,24,24,24,24,24};
 const uint8_t im[14]={31,15,31,14,31,14,0,0,0,0,0,0,24,0};
 const unsigned max[]={0,16384,16384,2048,256};
 unsigned count=0;
 for(unsigned mode=1;mode<=4;mode++)for(unsigned raw=0;raw<max[mode];raw++)for(unsigned unit=0;unit<2;unit++){
  N12LcdFrames a,b;
  memset(&a,0x55,sizeof a);memset(&b,0xaa,sizeof b);
  assert(n12_numeric_render(&a,mode,(uint16_t)raw,unit));
  assert(n12_numeric_render(&b,mode,(uint16_t)raw,unit));
  for(unsigned j=0;j<14;j++){
   assert((a.segments[j]^b.segments[j])==(uint8_t)~sm[j]);
   assert((a.indicators[j]^b.indicators[j])==(uint8_t)~im[j]);
  }
  assert(a.indicators[4]==(uint8_t)((0x55&~31u)|(mode==1?13:mode==2?12:mode==3?15:unit?24:12)));
  assert((a.indicators[0]&4)==(mode<3&&raw<10000?4:0));
  N12LcdFrames c=a,d=a;
  n12_climate_indicators(c.indicators,0xff,7);
  n12_temperature_render(c.segments,c.indicators,44);
  n12_numeric_render(&c,mode,(uint16_t)raw,unit);
  n12_numeric_render(&d,mode,(uint16_t)raw,unit);
  n12_climate_indicators(d.indicators,0xff,7);
  n12_temperature_render(d.segments,d.indicators,44);
  assert(!memcmp(&c,&d,sizeof c));
  count++;
 }
 N12LcdFrames a={0},b=a;
 assert(!n12_numeric_render(&a,0,0,0)&&!n12_numeric_render(&a,4,256,0)&&!memcmp(&a,&b,sizeof a));
 /* 12.1 candidate: raw 121 -> blank, 1, 2, 1. */
 assert(n12_numeric_render(&a,2,121,0));
 N12LcdFrames expected={0};expected.indicators[0]=4;expected.indicators[4]=12;expected.indicators[5]=6;expected.indicators[12]=24;
 const uint8_t digits[]={11,1,2,1};
 for(unsigned j=0;j<4;j++)n12_display_digit(expected.segments,expected.indicators,(N12Digit)j,digits[j]);
 assert(!memcmp(&a,&expected,sizeof a));
 printf("Numeric renderer: %u raw/unit combinations, ownership and HVAC coexistence\n",count);
}
