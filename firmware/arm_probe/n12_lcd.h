#ifndef N12_LCD_H
#define N12_LCD_H
#include "n12_display.h"
#include "n12_info.h"
/* Foreground-only snapshot model. No transmission or assumed scheduler period. */
/* SPI RAM order: 2000113a, 20001148, 20001156.
 * Known digit/temperature bits have isolated helpers; other bits stay opaque.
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
/* Disable text only; retain independent control and INFO state.
 * Empty enabled text is intentionally blank, not a restore request. */
static inline void n12_lcd_text_disable(N12Lcd *s){s->enabled=0;}
static inline void n12_lcd_clear(N12Lcd *s){s->enabled=0;s->flags_valid=0;n12_info_cancel(&s->info);}
/* Compose directly into caller-owned storage. The value-returning API
 * remains available for existing offline callers. */
static inline void n12_lcd_snapshot_into(N12Lcd *s,const N12LcdFrames *base,N12LcdFrames *out,uint32_t now,int gate){
 *out=*base;
 if(s->enabled)n12_display_text(out->first,out->second,out->spi,s->text,s->length);
 if(s->flags_valid)n12_display_control(out->control,s->flags);
 out->control[4]=n12_info_byte(&s->info,out->control[4],now,gate);
}
static inline N12LcdFrames n12_lcd_snapshot(N12Lcd *s,const N12LcdFrames *base,uint32_t now,int gate){
 N12LcdFrames out;
 n12_lcd_snapshot_into(s,base,&out,now,gate);
 return out;
}
/* Stock 26d0..26fa: exact byte arithmetic, including invalid BCD encodings.
 * The fan/power sentinel takes precedence over the setpoint.
 */
static inline uint8_t n12_setpoint_renderer_arg(const uint8_t d[4]){
 if(!(d[3]&0x78u))return 0xfe;
 unsigned t=10u*(d[1]>>4)+(d[1]&15u);
 return (uint8_t)(2u*t+((d[2]&0x38u)!=0));
}
/* Explicit offline overlay; caller passes only fresh, qualified samples.
 * Conservative ambient policy: reject zero, negative and >49 C candidates
 * until physical signed encoding is established. No fallback on stale AMB.
 * Setpoint uses stock byte arithmetic, not calibrated units.
 */
static inline int n12_lcd_climate(N12LcdFrames *f,const uint8_t *climate,unsigned climate_dlc,const uint8_t *ambient,unsigned ambient_dlc){
 if(!f||!climate||climate_dlc!=4)return 0;
 int amb=(climate[0]&2u)!=0;
 uint8_t raw;
 if(amb){
  if(!ambient||ambient_dlc!=8)return 0;
  uint8_t c2=(uint8_t)(((ambient[5]&3u)<<6)+(ambient[6]>>2)+40u);
  if(c2<=100||c2>149)return 0;
  raw=n12_ambient_renderer_arg(ambient[5],ambient[6]);
 }else raw=n12_setpoint_renderer_arg(climate);
 n12_temperature_render(f->segments,f->indicators,raw);
 f->indicators[6]=(uint8_t)((f->indicators[6]&~2u)|(amb?2u:0u));
 return 1;
}
/* Stock 254c..2696: A[1] flag/airflow byte. Caller supplies previous
 * qualified A[1]; unknown airflow codes retain bits 3/4/6.
 */
static inline uint8_t n12_climate_a1(uint8_t previous,const uint8_t d[4]){
 uint8_t a=(uint8_t)((previous&~0x85u)|((d[0]&0x40u)<<1)|((d[0]&0x10u)>>2)|((d[0]&4u)>>2));
 unsigned code=((d[2]&5u)<<4)|((d[3]>>4)&8u);
 switch(code){
 case 0x10:return (uint8_t)((a&0xa7u)|0x08u);
 case 0x18:return (uint8_t)((a&0xa7u)|0x18u);
 case 0x08:return (uint8_t)((a&0xa7u)|0x10u);
 case 0x48:return (uint8_t)((a&0xa7u)|0x50u);
 case 0x40:return (uint8_t)((a&0xa7u)|0x40u);
 default:return a;
 }
}
/* Stock 1390..1488 and 14b4..150c. Logical bits only.
 * A[2] low nibble is fan; temperature renderer owns separate bits.
 */
static inline void n12_climate_indicators(uint8_t b[14],uint8_t a1,uint8_t fan){
 fan&=15u;
 b[9]=(uint8_t)((b[9]&~0x1eu)|(fan?6u:0u)|(fan>=2?8u:0u)|(fan>=3?16u:0u));
 b[8]=(uint8_t)((b[8]&~0x0du)|(fan>=4?1u:0u)|(fan>=5?4u:0u)|((fan&&(a1&1u))?8u:0u));
 if(fan)b[8]=(uint8_t)((b[8]&~16u)|((a1&2u)<<3));
 b[6]=(uint8_t)((b[6]&~4u)|((fan&&(a1&1u))?4u:0u));
 b[7]=(uint8_t)((b[7]&~0x1du)|1u|(a1&128u?4u:8u)|((fan&&(a1&4u))?16u:0u));
 b[11]=(uint8_t)((b[11]&~2u)|(fan>=7?2u:0u));
 b[12]=(uint8_t)((b[12]&~7u)|1u|((a1&64u)>>5)|((a1&16u)>>2));
 b[13]=(uint8_t)((b[13]&~0x0cu)|(fan>=6?8u:0u)|((a1&8u)>>1));
}
/* Independent from temperature: valid 2A0 can update flags even if AMB
 * data is unavailable. A[1] history must be supplied by the caller.
 */
static inline int n12_lcd_climate_status(N12LcdFrames *f,const uint8_t *d,unsigned dlc,uint8_t *a1){
 if(!f||!d||dlc!=4||!a1)return 0;
 *a1=n12_climate_a1(*a1,d);
 unsigned fan=(d[3]>>3)&15u;
 n12_climate_indicators(f->indicators,*a1,(uint8_t)(fan?fan-1:0));
 return 1;
}
/* Stock scheduler 4e90: 10-tick events under normal clocks.
 * Caller must qualify base templates and their freshness.
 * No hardware access; output is a candidate frame only.
 */
typedef struct {uint8_t phase;} N12LcdSchedule;
static inline uint16_t n12_lcd_schedule(N12LcdSchedule *s,const N12LcdFrames *f,int qualified,uint8_t data[8]){
 if(!s)return 0;
 if(!qualified||!f||!data||s->phase>=10){s->phase=0;return 0;}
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
