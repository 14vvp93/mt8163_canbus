#ifndef N12_LOCAL_CLOCK_H
#define N12_LOCAL_CLOCK_H
#include "n12_local_lcd.h"
#include "n12_gesture.h"
/* Qualified clock pair, not a free-running clock. Stock UART85 validates
 * fields independently; this overlay deliberately requires a valid pair. */
typedef struct {uint32_t tick;uint8_t hour,minute,valid;} N12LocalClock;
static inline int n12_clock_observe(N12LocalClock *c,const uint8_t *d,unsigned n,uint32_t tick){
 if(!c)return 0;
 if(!d||n!=2||(d[0]&127u)>=24||d[1]>=60||
    (c->valid&&(uint32_t)(tick-c->tick)>UINT32_MAX/2u)){
  *c=(N12LocalClock){0};return 0;
 }
 *c=(N12LocalClock){tick,(uint8_t)(d[0]&127u),d[1],1};return 1;
}
/* Stock 1900 clock branch: indicator byte3 bit2 from phase >=5.
 * Phase is explicitly provided, not derived from wall time. */
static inline int n12_clock_render(N12LcdFrames *f,const N12LocalClock *c,uint32_t now,uint32_t limit,unsigned phase){
 if(!f||!c||!c->valid||c->hour>=24||c->minute>=60||limit>UINT32_MAX/2u||
    (uint32_t)(now-c->tick)>limit)return 0;
 uint8_t *b=f->indicators;
 b[0]&=(uint8_t)~4u;b[3]&=(uint8_t)~6u;b[4]&=(uint8_t)~31u;
 b[5]&=(uint8_t)~14u;b[12]&=(uint8_t)~24u;
 if(phase>=5)b[3]|=4u;
 uint8_t d[]={c->hour/10,c->hour%10,c->minute/10,c->minute%10};
 for(unsigned j=0;j<4;j++)n12_display_digit(f->segments,b,(N12Digit)j,d[j]);
 return 1;
}
typedef struct {N12LocalPage page;uint8_t active;} N12LocalControl;
/* Consume each recognizer result once, not a retained diagnostic mailbox.
 * No physical INFO pulse, RESET or media command generated here. */
static inline int n12_local_action(N12LocalControl *s,N12GestureAction a,int gate){
 if(!s)return 0;
 if(!gate){*s=(N12LocalControl){0};return 0;}
 switch(a.action){
 case N12_G_ENTER:s->active=1;return 1;
 case N12_G_EXIT:s->active=0;return 1;
 case N12_G_NEXT:case N12_G_PREV:
  return s->active&&n12_local_move(&s->page,a.action==N12_G_NEXT?1:-1);
 default:return 0;
 }
}
/* Explicit alternative to vehicle INFO dispatch; no scheduler wiring. */
static inline int n12_local_full_compose(N12Lcd *lcd,N12LcdInput *input,const N12LcdFrames *base,N12LcdFrames *out,N12LocalControl *control,const N12LocalClock *clock,const BkState *vehicle,uint32_t now,uint32_t limit,unsigned phase,int qualified,int gate,unsigned *layers){
 if(control&&(!qualified||!gate))*control=(N12LocalControl){0};
 const N12LocalPage *page=control&&control->active?&control->page:0;
 if(!n12_local_lcd_compose(lcd,input,base,out,page,vehicle,now,limit,qualified,gate,layers))return 0;
 if(page&&!page->mode&&n12_clock_render(out,clock,now,limit,phase))*layers|=N12_LCD_LOCAL_NUMERIC;
 return 1;
}
#endif
