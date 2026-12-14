#ifndef N12_NUMERIC_RENDER_H
#define N12_NUMERIC_RENDER_H
#include "n12_lcd.h"
/* Shared stock 1900 entry masks and four digit placement. */
static inline void n12_numeric_clear(uint8_t b[14]){
 b[0]&=(uint8_t)~4u;b[3]&=(uint8_t)~6u;b[4]&=(uint8_t)~31u;
 b[5]&=(uint8_t)~14u;b[12]&=(uint8_t)~24u;
}
static inline void n12_numeric_digits(N12LcdFrames *f,const uint8_t d[4]){
 for(unsigned j=0;j<4;j++)n12_display_digit(f->segments,f->indicators,(N12Digit)j,d[j]);
}
/* Stock 1900 modes 1..4, logical buffers only. No physical labels.
 * Caller qualifies the raw source. No output on invalid mode/unit. */
static inline int n12_numeric_render(N12LcdFrames *f,unsigned mode,uint16_t raw,unsigned unit){
 if(!f||mode<1||mode>4||unit>1||(mode==4&&raw>255))return 0;
 uint8_t *b=f->indicators;
 n12_numeric_clear(b);
 unsigned special=raw>=(mode<3?10000u:mode==3?2000u:253u);
 if(mode<3){
  b[5]|=mode==1?10u:6u;b[12]|=24u;b[4]|=mode==1?13u:12u;
  if(!special)b[0]|=4u;
 }else if(mode==3)b[4]|=15u;
 else{b[5]|=4u;b[4]|=unit?24u:12u;b[3]|=2u;}
 uint8_t d[4]={11,11,11,11};
 if(special){for(unsigned j=mode==4?1u:0u;j<4;j++)d[j]=10;}
 else{
  d[0]=raw>=1000?(uint8_t)(raw/1000):11;
  d[1]=raw>=100?(uint8_t)(raw/100%10):11;
  d[2]=(mode<3||raw>=10)?(uint8_t)(raw/10%10):11;
  d[3]=(uint8_t)(raw%10);
 }
 n12_numeric_digits(f,d);
 return 1;
}
#endif
