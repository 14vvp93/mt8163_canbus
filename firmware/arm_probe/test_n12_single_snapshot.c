#include "n12_recovery.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 N12Recovery r={0};
 n12_qkeys_init(&r.model,2);n12_qkeys_qualify(&r.model,0);
 r.model.core.stock.state.seen401=1;r.model.core.stock.state.seen433=1;
 assert(n12_adapter_host_info_policy(&r.model.core,1));
 assert(n12_qkeys_gesture_exclusive(&r.model,1000,5000));
 assert(n12_qkeys_local_enable(&r.model));r.model.local.active=1;
 uint8_t d[]={23,59};assert(n12_clock_observe(&r.model.clock,d,2,0));
 uint8_t frame[20]={0};frame[1]=4;frame[10]=8;frame[11]=1;frame[12]=34;frame[13]=255;frame[14]=254;frame[16]=121;frame[17]=1;frame[18]=194;
 assert(bk_observe(&r.vehicle,frame,20,0));
 uint8_t climate[]={0x54,0x22,1,0x20},aux[]={12,6,2};
 assert(n12_lcd_input_observe(&r.model.core.display.input,0x2a0,climate,4,0,0));
 assert(n12_lcd_text(&r.model.core.display.lcd,(const uint8_t*)"MAZDA",5));
 for(unsigned x=0;x<256;x++)for(unsigned mode=0;mode<5;mode++)for(unsigned phase=0;phase<11;phase++){
  N12LcdFrames base,old;memset(&base,x,sizeof base);old=base;
  r.model.local.page.mode=(uint8_t)mode;
  N12RecOverlay ctx={&r,500};
  assert(n12_rec_local_overlay(&old,&ctx)==N12_LCD_LOCAL_NUMERIC);
  N12LcdService a=r.model.core.display,b=a;
  a.spi.phase=b.spi.phase=(uint8_t)phase;
  a.can.phase=b.can.phase=(uint8_t)(phase%10);
  N12LcdOutput oa={0},ob={0};
  unsigned ma=n12_lcd_service_event(&a,&old,aux,500,1,1,0,1,1,&oa);
  unsigned mb=n12_lcd_service_event_overlay(&b,&base,aux,500,1,1,0,1,1,&ob,n12_rec_local_overlay,&ctx);
  assert(ma==mb&&a.spi.phase==b.spi.phase&&a.can.phase==b.can.phase);
  assert(ob.layers==(oa.layers|N12_LCD_LOCAL_NUMERIC));
  if(ma&1)assert(oa.can_id==ob.can_id&&!memcmp(oa.can_data,ob.can_data,8));
  if(ma&2)assert(oa.spi.length==ob.spi.length&&!memcmp(oa.spi.wire,ob.spi.wire,oa.spi.length));
 }
 puts("Single LCD snapshot: 14080 base/mode/phase comparisons");
}
