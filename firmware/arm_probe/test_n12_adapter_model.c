#include "n12_adapter_model.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 N12AdapterModel s;N12StockBatch b;N12LcdOutput o;N12LcdFrames base={0};
 const uint8_t aux[]={12,6,2},climate[]={0x54,0x22,1,0x20},gate[]={0,0,0,0};
 n12_adapter_init(&s);
 assert(!n12_adapter_rx(&s,0x401,gate,4,0,0,&b));
 n12_adapter_qualify(&s,0);
 assert(n12_adapter_rx(&s,0x401,gate,4,1,1,&b)==1);
 assert(n12_adapter_rx(&s,0x2a0,climate,4,2,2,&b)==1);
 assert(s.display.input.a1==s.stock.state.climate_a[1]);
 assert(n12_lcd_text(&s.display.lcd,(const uint8_t*)"MAZDA",5));
 assert(n12_adapter_adc(&s,0x11,1,&b)==N12_KEY_INFO&&!b.count);
 s.display.can.phase=7;s.display.spi.phase=2;
 assert(n12_adapter_event(&s,&base,aux,3,1,1,0,&b,&o)==3);
 assert(o.can_id==0x28f&&(o.can_data[4]&8)&&o.layers==3);
 assert(n12_adapter_adc(&s,0x11,0,&b)==N12_KEY_INFO);
 s.display.can.phase=7;
 assert(n12_adapter_event(&s,&base,aux,4,1,0,0,&b,&o)==1&&!(o.can_data[4]&8));
 assert(n12_adapter_adc(&s,0x30,1,&b)==N12_KEY_UART&&b.count==1&&b.messages[0].data[0]==0x30);
 assert(n12_adapter_adc(&s,0x30,1,&b)==N12_KEY_UNCHANGED&&!b.count);
 s.display.can.phase=1;
 assert(n12_adapter_event(&s,&base,aux,5,1,0,0,&b,&o)==1&&o.can_id==0x290);
 assert(!memcmp(o.can_data+1,"MAZDA  ",7));
 assert(!n12_adapter_rx(&s,0x2a0,climate,4,1,5,&b));
 assert(!n12_adapter_rx(&s,0x401,gate,4,1,3000,&b));
 n12_adapter_loss(&s);
 assert(!s.qualified&&!s.adc_owned&&!s.display.input.a1_valid&&s.display.lcd.enabled);
 assert(!n12_adapter_event(&s,&base,aux,6,1,1,7,&b,&o)&&!b.count);
 n12_adapter_qualify(&s,0);
 assert(n12_adapter_rx(&s,0x401,gate,4,7,7,&b)==1);
 assert(n12_adapter_adc(&s,0x11,1,&b)==N12_KEY_INFO);
 s.stock.state.mode_ec=128;
 assert(!n12_adapter_event(&s,&base,aux,8,1,1,7,&b,&o)&&!s.adc_owned&&!b.count);
 /* Host gate differs from ADC gate only by explicit opt-in.
  * 433 remains fully processed, including door and ambient state. */
 for(unsigned f=0;f<2;f++)for(unsigned g=0;g<2;g++)for(unsigned policy=0;policy<2;policy++){
  n12_adapter_init(&s);n12_adapter_qualify(&s,0);
  uint8_t amb[8]={0x80,0,0,0,0,0,240,0};
  if(f)assert(n12_adapter_rx(&s,0x401,gate,1,10,10,&b)==1);
  if(g)assert(n12_adapter_rx(&s,0x433,amb,8,10,10,&b)==1);
  assert(n12_adapter_host_info_policy(&s,policy));
  unsigned allowed=f&&(!g||policy);
  assert(n12_adapter_host_info_start(&s,11,0)==allowed);
  assert(n12_adapter_adc(&s,0x11,1,&b)==(f&&!g?N12_KEY_INFO:N12_KEY_UART));
  if(allowed)assert(!n12_adapter_host_info_policy(&s,!policy));
  s.display.can.phase=7;
  assert(n12_adapter_event(&s,&base,aux,12,1,0,0,&b,&o)==1);
  assert(!!(o.can_data[4]&8)==(allowed||(f&&!g)));
  if(g)assert(s.stock.state.seen433&&s.stock.state.raw433_c2==100&&s.stock.state.uart40[0]==128);
  n12_adapter_loss(&s);assert(!s.host_info_independent&&!s.display.lcd.info.duration);
 }
 /* A released ADC MODE must not suppress an active host pulse. */
 n12_adapter_init(&s);n12_adapter_qualify(&s,0);
 assert(n12_adapter_rx(&s,0x401,gate,1,20,20,&b)==1);
 assert(n12_adapter_adc(&s,0x11,1,&b)==N12_KEY_INFO);
 assert(n12_adapter_adc(&s,0x11,0,&b)==N12_KEY_INFO);
 assert(n12_adapter_host_info_start(&s,21,0));
 s.display.can.phase=7;
 assert(n12_adapter_event(&s,&base,aux,22,1,0,0,&b,&o)==1&&(o.can_data[4]&8));
 s.display.can.phase=7;
 assert(n12_adapter_event(&s,&base,aux,221,1,0,0,&b,&o)==1&&!(o.can_data[4]&8));
 puts("Adapter model: qualified CAN, LCD, ADC routing, loss and inhibit passed");
 return 0;
}
