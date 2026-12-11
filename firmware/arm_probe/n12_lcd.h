#ifndef N12_LCD_H
#define N12_LCD_H
#include "n12_display.h"
#include "n12_info.h"
/* Foreground-only snapshot model. No transmission or assumed scheduler period. */
/* SPI RAM order: 2000113a, 20001148, 20001156.
 * Segment and indicator buffers are opaque until exact bit mapping is recovered.
 */
typedef struct {uint8_t control[8],first[8],second[8],extra[8],spi[14],segments[14],indicators[14];} N12LcdFrames;
typedef struct {N12Info info;uint8_t text[12],length,enabled,flags,flags_valid;} N12Lcd;
static inline int n12_lcd_text(N12Lcd *s,const uint8_t *text,unsigned n){
 if(n>12||(!text&&n))return 0;
 for(unsigned i=0;i<n;i++)if(text[i]<32||text[i]>126)return 0;
 for(unsigned i=0;i<n;i++)s->text[i]=text[i];
 s->length=(uint8_t)n;s->enabled=1;return 1;
}
/* Explicit validity supplied by caller; not raw CAN climate flags. */
static inline void n12_lcd_control(N12Lcd *s,uint8_t flags,int valid){
 s->flags=flags;s->flags_valid=valid!=0;
}
static inline void n12_lcd_clear(N12Lcd *s){s->enabled=0;s->flags_valid=0;n12_info_cancel(&s->info);}
static inline N12LcdFrames n12_lcd_snapshot(N12Lcd *s,const N12LcdFrames *base,uint32_t now,int gate){
 N12LcdFrames out=*base;
 if(s->enabled)n12_display_text(out.first,out.second,out.spi,s->text,s->length);
 if(s->flags_valid)n12_display_control(out.control,s->flags);
 out.control[4]=n12_info_byte(&s->info,out.control[4],now,gate);
 return out;
}
/* Stock scheduler 4e90: invocation counts, not milliseconds.
 * Caller must qualify base templates and their freshness.
 * No hardware access; output is a candidate frame only.
 */
typedef struct {uint8_t phase;} N12LcdSchedule;
static inline uint16_t n12_lcd_schedule(N12LcdSchedule *s,const N12LcdFrames *f,int qualified,uint8_t data[8]){
 if(!qualified||!f||!data){s->phase=0;return 0;}
 const uint8_t *src;
 uint16_t id;
 switch(++s->phase){
 case 2:src=f->first;id=0x290;break;
 case 4:src=f->second;id=0x291;break;
 case 6:src=f->extra;id=0x292;break;
 case 8:src=f->control;id=0x28f;break;
 case 10:s->phase=0;return 0;
 default:return 0;
 }
 for(unsigned i=0;i<8;i++)data[i]=src[i];
 return id;
}
#endif
