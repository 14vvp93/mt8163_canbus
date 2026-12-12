#ifndef N12_LCD_INPUT_H
#define N12_LCD_INPUT_H
#include "n12_lcd.h"
/* Foreground only. Explicit qualification, independent of UART session.
 * Age limit is a research policy, not measured stock cadence.
 */
enum {N12_LCD_MAX_AGE=2000,N12_LCD_STATUS=1,N12_LCD_TEMPERATURE=2};
typedef struct {
 uint32_t climate_tick,ambient_tick;
 uint8_t climate[4],ambient[8],a1,climate_seen,ambient_seen,a1_valid;
} N12LcdInput;
static inline void n12_lcd_input_reset(N12LcdInput *s){*s=(N12LcdInput){0};}
static inline void n12_lcd_input_seed(N12LcdInput *s,uint8_t a1){
 s->a1=a1;s->a1_valid=1;s->climate_seen=0;
}
static inline void n12_lcd_input_expire(N12LcdInput *s,uint32_t now){
 if(s->climate_seen&&(uint32_t)(now-s->climate_tick)>N12_LCD_MAX_AGE){
  s->climate_seen=0;s->a1_valid=0;
 }
 if(s->ambient_seen&&(uint32_t)(now-s->ambient_tick)>N12_LCD_MAX_AGE)s->ambient_seen=0;
}
/* tick is the capture tick; now is foreground time. Caller validates the
 * bus, standard identifier, non-RTR and chronological delivery.
 * Reject stale arrivals, rather than revive invalidated history.
 */
static inline int n12_lcd_input_observe(N12LcdInput *s,uint16_t id,const uint8_t *data,unsigned dlc,uint32_t tick,uint32_t now){
 if(!s||!data||(uint32_t)(now-tick)>N12_LCD_MAX_AGE)return 0;
 if(!((id==0x2a0&&dlc==4)||(id==0x433&&dlc==8)))return 0;
 n12_lcd_input_expire(s,now);
 if(id==0x2a0){
  if(s->climate_seen&&(uint32_t)(now-tick)>(uint32_t)(now-s->climate_tick))return 0;
  if(s->a1_valid)s->a1=n12_climate_a1(s->a1,data);
  for(unsigned j=0;j<4;j++)s->climate[j]=data[j];
  s->climate_tick=tick;s->climate_seen=1;
 }else{
  if(s->ambient_seen&&(uint32_t)(now-tick)>(uint32_t)(now-s->ambient_tick))return 0;
  for(unsigned j=0;j<8;j++)s->ambient[j]=data[j];
  s->ambient_tick=tick;s->ambient_seen=1;
 }
 return 1;
}
/* Return the applied climate layers, not a guarantee of physical validity.
 * Always build from a caller-qualified BASE, never a previous overlay.
 * Losing qualification cancels overlays and INFO, invalidates input history;
 * output is untouched and must not be scheduled on that call.
 */
static inline int n12_lcd_compose(N12Lcd *lcd,N12LcdInput *s,const N12LcdFrames *base,N12LcdFrames *out,uint32_t now,int qualified,int info_gate,unsigned *layers){
 if(layers)*layers=0;
 if(!lcd||!s)return 0;
 if(!qualified){
  n12_lcd_input_reset(s);n12_info_cancel(&lcd->info);
  return 0;
 }
 if(!base||!out||base==out||!layers)return 0;
 n12_lcd_input_expire(s,now);
 n12_lcd_snapshot_into(lcd,base,out,now,info_gate);
 if(s->climate_seen){
  if(s->a1_valid){
   unsigned n=(s->climate[3]>>3)&15u;
   n12_climate_indicators(out->indicators,s->a1,(uint8_t)(n?n-1:0));
   *layers|=N12_LCD_STATUS;
  }
  if(n12_lcd_climate(out,s->climate,4,s->ambient_seen?s->ambient:0,s->ambient_seen?8:0))*layers|=N12_LCD_TEMPERATURE;
 }
 return 1;
}
#endif
