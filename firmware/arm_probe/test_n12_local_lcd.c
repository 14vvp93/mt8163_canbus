#include "n12_local_lcd.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 N12Lcd lcd={0};N12LcdInput input={0};BkState vehicle;N12LocalPage page={0};
 N12LcdFrames base,out,expected;unsigned layers,base_layers;
 uint32_t t=UINT32_MAX-20u;
 uint8_t r[20]={0};r[1]=4;r[10]=8;r[11]=1;r[12]=34;r[13]=255;r[14]=254;r[16]=121;r[17]=1;r[18]=194;
 uint8_t climate[]={0x54,0x22,1,0x20};
 bk_reset(&vehicle);assert(bk_observe(&vehicle,r,20,t));
 n12_lcd_input_seed(&input,0);
 assert(n12_lcd_input_observe(&input,0x2a0,climate,4,t,t));
 assert(n12_lcd_text(&lcd,(const uint8_t*)"MAZDA",5));
 for(unsigned pattern=0;pattern<256;pattern++){
  memset(&base,pattern,sizeof base);
  for(unsigned mode=0;mode<5;mode++){
   assert(n12_local_select(&page,mode));
   assert(n12_lcd_compose(&lcd,&input,&base,&expected,t+50,1,0,&base_layers));
   assert(n12_local_lcd_compose(&lcd,&input,&base,&out,&page,&vehicle,t+50,50,1,0,&layers));
   if(mode){
    const uint16_t raw[]={0,16382,121,450,34};
    assert(n12_numeric_render(&expected,mode,raw[mode],mode==4));
   }
   assert(layers==(base_layers|(mode?N12_LCD_LOCAL_NUMERIC:0)));
   assert(!memcmp(&out,&expected,sizeof out));
   assert(n12_lcd_compose(&lcd,&input,&base,&expected,t+51,1,0,&base_layers));
   assert(n12_local_lcd_compose(&lcd,&input,&base,&out,&page,&vehicle,t+51,50,1,0,&layers));
   assert(layers==base_layers&&!memcmp(&out,&expected,sizeof out));
  }
 }
 expected=out;
 assert(!n12_local_lcd_compose(&lcd,&input,&base,&out,&page,&vehicle,t+51,50,0,0,&layers));
 assert(!layers&&!memcmp(&out,&expected,sizeof out));
 bk_reset(&vehicle);
 assert(n12_local_lcd_compose(&lcd,&input,&base,&out,&page,&vehicle,t+51,50,1,0,&layers));
 assert(!(layers&N12_LCD_LOCAL_NUMERIC));
 puts("Local LCD: 1280 fresh and 1280 stale compositions, climate/text coexistence and loss");
}
