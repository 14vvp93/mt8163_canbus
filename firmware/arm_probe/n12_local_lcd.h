#ifndef N12_LOCAL_LCD_H
#define N12_LOCAL_LCD_H
#include "n12_local_page.h"
#include "n12_numeric_render.h"
#include "n12_lcd_input.h"
/* Isolated composition: local selection never implies receiver page evidence.
 * No output scheduling or gesture routing. Fresh base supplied each call. */
enum {N12_LCD_LOCAL_NUMERIC=4};
static inline int n12_local_lcd_compose(N12Lcd *lcd,N12LcdInput *input,const N12LcdFrames *base,N12LcdFrames *out,const N12LocalPage *page,const BkState *vehicle,uint32_t now,uint32_t limit,int qualified,int info_gate,unsigned *layers){
 if(!n12_lcd_compose(lcd,input,base,out,now,qualified,info_gate,layers))return 0;
 N12LocalNumber n;
 if(n12_local_number(page,vehicle,now,limit,&n)&&n12_numeric_render(out,n.mode,n.raw,n.unit))
  *layers|=N12_LCD_LOCAL_NUMERIC;
 return 1;
}
#endif
