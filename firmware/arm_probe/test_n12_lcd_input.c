#include "n12_lcd_input.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
int main(void){
 N12Lcd lcd={0};N12LcdInput input={0};
 N12LcdFrames base,out,expected;
 memset(&base,0x55,sizeof base);
 uint8_t c[4]={0x54,0x23,1,64},a[8]={0,0,0,0,0,1,64,0};
 unsigned layers=99;
 assert(n12_lcd_text(&lcd,(const uint8_t*)"MAZDA",5));
 n12_lcd_control(&lcd,0x20,1);
 assert(n12_lcd_compose(&lcd,&input,&base,&out,0,1,0,&layers)&&!layers);
 expected=n12_lcd_snapshot(&lcd,&base,0,0);
 assert(!memcmp(&out,&expected,sizeof out));
 n12_lcd_input_seed(&input,0x22);
 assert(n12_lcd_input_observe(&input,0x2a0,c,4,100,100));
 assert(input.a1==0xaf);
 /* Unmatched airflow must retain the earlier observed pattern, even
  * when no composition occurred between frames. */
 c[2]=0;
 assert(n12_lcd_input_observe(&input,0x2a0,c,4,101,101));
 assert(input.a1==0xaf);
 assert(n12_info_start(&lcd.info,101,0,1));
 assert(n12_lcd_compose(&lcd,&input,&base,&out,101,1,1,&layers)&&layers==3);
 expected=n12_lcd_snapshot(&lcd,&base,101,1);
 n12_climate_indicators(expected.indicators,0xaf,7);
 assert(n12_lcd_climate(&expected,c,4,0,0));
 assert(!memcmp(&out,&expected,sizeof out));
 assert(out.control[4]&8);
 c[0]|=2;
 assert(n12_lcd_input_observe(&input,0x2a0,c,4,102,102));
 assert(n12_lcd_compose(&lcd,&input,&base,&out,102,1,1,&layers)&&layers==1);
 assert(n12_lcd_input_observe(&input,0x433,a,8,103,103));
 assert(n12_lcd_compose(&lcd,&input,&base,&out,103,1,1,&layers)&&layers==3);
 /* C2=120 -> 20 C candidate. */
 expected=n12_lcd_snapshot(&lcd,&base,103,1);
 n12_climate_indicators(expected.indicators,0xaf,7);
 assert(n12_lcd_climate(&expected,c,4,a,8));
 assert(!memcmp(&out,&expected,sizeof out));
 assert(!n12_lcd_input_observe(&input,0x433,a,7,104,104));
 assert(!n12_lcd_input_observe(&input,0x433,a,8,102,104));
 assert(!n12_lcd_input_observe(&input,0x2a0,c,4,101,104));
 assert(!n12_lcd_input_observe(&input,0x201,a,8,104,104));
 assert(!n12_lcd_input_observe(&input,0x2a0,0,4,104,104));
 /* Exact age boundary, ambient expiry independent from climate. */
 assert(n12_lcd_input_observe(&input,0x2a0,c,4,2102,2102));
 assert(n12_lcd_compose(&lcd,&input,&base,&out,2103,1,1,&layers)&&layers==3);
 assert(n12_lcd_compose(&lcd,&input,&base,&out,2104,1,1,&layers)&&layers==1);
 assert(!input.ambient_seen);
 assert(n12_lcd_compose(&lcd,&input,&base,&out,4102,1,1,&layers)&&layers==1);
 assert(n12_lcd_compose(&lcd,&input,&base,&out,4103,1,1,&layers)&&!layers);
 assert(!input.a1_valid&&!input.climate_seen);
 expected=n12_lcd_snapshot(&lcd,&base,4103,1);
 assert(!memcmp(&out,&expected,sizeof out));
 assert(!n12_lcd_input_observe(&input,0x433,a,8,103,4103));
 c[0]&=(uint8_t)~2u;
 assert(n12_lcd_input_observe(&input,0x2a0,c,4,4104,4104));
 assert(n12_lcd_compose(&lcd,&input,&base,&out,4104,1,1,&layers)&&layers==2);
 n12_lcd_input_seed(&input,0x22);
 assert(n12_lcd_input_observe(&input,0x2a0,c,4,4105,4105));
 assert(n12_lcd_compose(&lcd,&input,&base,&out,4105,1,1,&layers)&&layers==3);
 assert(n12_info_start(&lcd.info,4105,1,1));
 expected=out;
 assert(!n12_lcd_compose(&lcd,&input,&base,&out,4106,0,1,&layers));
 assert(!layers&&!lcd.info.duration&&!input.a1_valid&&!input.climate_seen);
 assert(!memcmp(&out,&expected,sizeof out));
 assert(!n12_lcd_compose(&lcd,&input,&base,&base,4107,1,1,&layers));
 /* 32-bit tick wrap, and expired state never revives at later wrap. */
 n12_lcd_input_seed(&input,0);
 assert(n12_lcd_input_observe(&input,0x2a0,c,4,UINT32_MAX-100,UINT32_MAX-100));
 assert(n12_lcd_compose(&lcd,&input,&base,&out,50,1,0,&layers)&&layers==3);
 assert(n12_lcd_compose(&lcd,&input,&base,&out,1900,1,0,&layers)&&!layers);
 assert(n12_lcd_compose(&lcd,&input,&base,&out,50,1,0,&layers)&&!layers);
 puts("LCD composition: history, expiry, qualification and wrap passed");
}
