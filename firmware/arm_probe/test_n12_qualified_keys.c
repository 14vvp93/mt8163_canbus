#include "n12_qualified_keys.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void expect(const N12StockBatch *b,unsigned n,unsigned a,unsigned c){
 assert(b->count==n);
 if(n){assert(b->messages[0].type==0x12&&b->messages[0].length==1&&b->messages[0].data[0]==a);}
 if(n==2){assert(b->messages[1].type==0x12&&b->messages[1].length==1&&b->messages[1].data[0]==c);}
}
static void press(N12QualifiedKeys *s,unsigned selector,uint16_t sample,N12StockBatch *b){
 for(unsigned i=0;i<5;i++){n12_qkeys_sample(s,selector,sample,b);expect(b,0,0,0);}
 n12_qkeys_sample(s,selector,sample,b);
}
int main(void){
 N12QualifiedKeys s;N12StockBatch b;N12LcdOutput o;N12LcdFrames base={0};
 uint8_t can[8]={0}, gate[8]={0},climate[]={0x54,0x22,1,0x20},aux[]={12,6,2};
 can[6]=4;
 n12_qkeys_init(&s,7);
 assert(!n12_qkeys_rx(&s,0x470,can,8,0,0,&b));expect(&b,0,0,0);
 n12_qkeys_sample(&s,4,2176,&b);expect(&b,0,0,0);
 n12_qkeys_qualify(&s,0);
 assert(n12_qkeys_rx(&s,0x470,can,8,1,1,&b)&N12_STOCK_KEY_CHANGE);expect(&b,1,0x31,0);
 press(&s,10,3188,&b);expect(&b,0,0,0);
 can[6]=0;n12_qkeys_rx(&s,0x470,can,8,2,2,&b);expect(&b,0,0,0);
 press(&s,4,1470,&b);expect(&b,0,0,0);
 n12_qkeys_source_loss(&s,N12_KEY_SRC_ADC10,&b);expect(&b,2,0,0x12);
 n12_qkeys_sample(&s,4,4095,&b);expect(&b,1,0,0);
 assert(n12_qkeys_rx(&s,0x401,gate,4,3,3,&b)==1);
 assert(n12_qkeys_rx(&s,0x2a0,climate,4,4,4,&b)==1);
 assert(s.core.display.input.a1==s.core.stock.state.climate_a[1]);
 assert(n12_lcd_text(&s.core.display.lcd,(const uint8_t*)"MAZDA",5));
 /* A fresh MODE press contributes INFO without UART. */
 n12_qkeys_source_loss(&s,N12_KEY_SRC_ADC4,&b);
 press(&s,4,2176,&b);expect(&b,0,0,0);assert(s.keys.info);
 s.core.display.can.phase=7;s.core.display.spi.phase=2;
 assert(n12_qkeys_event(&s,&base,aux,5,1,1,0,&b,&o)==3);
 assert(o.can_id==0x28f&&(o.can_data[4]&8));
 s.core.display.can.phase=1;
 assert(n12_qkeys_event(&s,&base,aux,6,1,0,0,&b,&o)==1&&o.can_id==0x290);
 assert(!memcmp(o.can_data+1,"MAZDA  ",7));
 n12_qkeys_rx(&s,0x433,gate,8,7,7,&b);assert(!s.keys.info);
 s.core.display.can.phase=7;
 assert(n12_qkeys_event(&s,&base,aux,8,1,0,0,&b,&o)==1&&!(o.can_data[4]&8));
 n12_qkeys_sample(&s,4,4095,&b);expect(&b,0,0,0);
 /* Reject stale CAN; no implicit release on invalid input. */
 can[6]=4;
 assert(!n12_qkeys_rx(&s,0x470,can,8,0,3000,&b));expect(&b,0,0,0);
 assert(n12_qkeys_rx(&s,0x470,can,8,9,9,&b)&N12_STOCK_KEY_CHANGE);expect(&b,1,0x31,0);
 n12_qkeys_source_loss(&s,N12_KEY_SRC_CAN,&b);expect(&b,1,0,0);
 /* Same valid CAN level after loss is a new policy press despite stock dedup. */
 assert(n12_qkeys_rx(&s,0x470,can,8,10,10,&b)&N12_STOCK_KEY_CHANGE);expect(&b,1,0x31,0);
 s.core.stock.state.mode_ec=128;
 assert(!n12_qkeys_event(&s,&base,aux,11,1,1,7,&b,&o));expect(&b,1,0,0);
 n12_qkeys_rx(&s,0x470,can,8,12,12,&b);expect(&b,0,0,0);
 s.core.stock.state.mode_ec=0;
 n12_qkeys_rx(&s,0x470,can,8,13,13,&b);expect(&b,1,0x31,0);
 n12_qkeys_loss(&s,&b);expect(&b,1,0,0);
 assert(!s.core.qualified&&s.keys.enabled==7&&s.core.display.lcd.enabled);
 n12_qkeys_loss(&s,&b);expect(&b,0,0,0);
 n12_qkeys_qualify(&s,0);
 press(&s,10,3188,&b);expect(&b,1,0x31,0);
 assert(!n12_qkeys_event(&s,0,aux,14,1,1,7,&b,&o));expect(&b,1,0,0);
 /* All sources disabled by mask; unrelated CAN behavior unchanged. */
 n12_qkeys_init(&s,0);n12_qkeys_qualify(&s,0);
 n12_qkeys_rx(&s,0x470,can,8,1,1,&b);expect(&b,0,0,0);
 press(&s,4,1470,&b);expect(&b,0,0,0);
 assert(n12_qkeys_rx(&s,0x401,gate,4,2,2,&b)==1);
 assert(s.core.stock.state.seen401);
 /* Each selector4 nominal key, with both INFO gate states.
  * Level-only policy must emit no duplicate press on marker2 repeat.
  * An already-routed MODE must not migrate to UART on gate loss. */
 const uint16_t samples[]={2176,1470,969,536,225,2752};
 for(unsigned g=0;g<2;g++)for(unsigned k=0;k<6;k++){
  n12_qkeys_init(&s,2);n12_qkeys_qualify(&s,0);
  if(g)assert(n12_qkeys_rx(&s,0x401,gate,4,0,0,&b)==1);
  press(&s,4,samples[k],&b);
  unsigned info=g&&k==0;
  expect(&b,info?0:1,0x11+k,0);
  assert(s.keys.info==info);
  for(unsigned j=0;j<240;j++){
   n12_qkeys_sample(&s,4,samples[k],&b);expect(&b,0,0,0);
  }
  if(info){
   assert(n12_qkeys_rx(&s,0x433,gate,8,1,1,&b)==1);
   expect(&b,0,0,0);assert(!s.keys.info&&!s.keys.active);
   n12_qkeys_sample(&s,4,samples[k],&b);expect(&b,0,0,0);
  }
  n12_qkeys_sample(&s,4,4095,&b);expect(&b,info?0:1,0,0);
  assert(!s.keys.info&&!s.keys.active&&!s.keys.held[1]);
  /* Fresh press after release uses the current gate, not prior route. */
  for(unsigned j=0;j<6;j++)n12_qkeys_sample(&s,4,samples[k],&b);
  expect(&b,1,0x11+k,0);
  n12_qkeys_source_loss(&s,N12_KEY_SRC_ADC4,&b);expect(&b,1,0,0);
 }
 puts("Qualified key composition: explicit sources, overlap, INFO, loss, inhibit passed");
 return 0;
}
