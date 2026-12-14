#include "n12_local_clock.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 N12LocalClock c={0};uint32_t t=UINT32_MAX-20u;
 for(unsigned hour=0;hour<256;hour++)for(unsigned minute=0;minute<256;minute++){
  uint8_t d[]={(uint8_t)hour,(uint8_t)minute};
  int valid=(hour&127u)<24&&minute<60;
  assert(n12_clock_observe(&c,d,2,t)==valid);
  N12LcdFrames a={0},b={0};
  assert(n12_clock_render(&a,&c,t+50,50,5)==valid);
  if(valid){
   b.indicators[3]=4;
   uint8_t digits[]={(hour&127u)/10,(hour&127u)%10,minute/10,minute%10};
   for(unsigned j=0;j<4;j++)n12_display_digit(b.segments,b.indicators,(N12Digit)j,digits[j]);
  }
  assert(!memcmp(&a,&b,sizeof a));
  assert(!n12_clock_render(&a,&c,t+51,50,5));
 }
 N12LocalControl s={0};
 assert(!n12_local_action(&s,(N12GestureAction){N12_G_NEXT,0},1));
 assert(n12_local_action(&s,(N12GestureAction){N12_G_ENTER,0},1));
 for(unsigned j=0;j<5;j++){
  assert(n12_local_action(&s,(N12GestureAction){N12_G_NEXT,0},1));
  assert(s.page.mode==(j+1)%5);
 }
 assert(n12_local_action(&s,(N12GestureAction){N12_G_PREV,0},1)&&s.page.mode==4);
 assert(!n12_local_action(&s,(N12GestureAction){N12_G_RESET,0},1)&&s.page.mode==4);
 assert(n12_local_action(&s,(N12GestureAction){N12_G_NEXT,0},1)&&!s.page.mode);
 uint8_t d[]={23,59};assert(n12_clock_observe(&c,d,2,t));
 N12Lcd lcd={0};N12LcdInput input={0};N12LcdFrames base={0},out;unsigned layers;
 assert(n12_local_full_compose(&lcd,&input,&base,&out,&s,&c,0,t,50,5,1,1,&layers));
 assert(layers==N12_LCD_LOCAL_NUMERIC);
 assert(n12_local_full_compose(&lcd,&input,&base,&out,&s,&c,0,t,50,5,1,0,&layers));
 assert(!layers&&!s.active&&!memcmp(&base,&out,sizeof out));
 puts("Local clock: 65536 input pairs, wrap, expiry, local action and gate isolation");
}
