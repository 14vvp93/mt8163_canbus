#ifndef N12_LCD_SERVICE_H
#define N12_LCD_SERVICE_H
#include "n12_lcd_input.h"
#include "n12_spi.h"
enum {N12_LCD_CAN_EVENT_MS=10,N12_LCD_CAN_CYCLE_EVENTS=10};
enum {N12_LCD_EMIT_CAN=1,N12_LCD_EMIT_SPI=2};
typedef struct {
 N12Lcd lcd;
 N12LcdInput input;
 N12LcdSchedule can;
 N12SpiSchedule spi;
} N12LcdService;
typedef struct {
 uint16_t can_id;
 uint8_t can_data[8];
 N12SpiPacket spi;
 unsigned layers;
} N12LcdOutput;
/* Ordered foreground RX records, before telemetry coalescing.
 * Caller checks queue integrity and qualification; no peripheral access.
 */
static inline int n12_lcd_service_observe(N12LcdService *s,const uint8_t *r,unsigned n,uint32_t tick,uint32_t now,int qualified){
 if(!s||!qualified||!r||n!=20||r[2]||r[3]||r[8]||r[9])return 0;
 uint16_t id=(uint16_t)(r[0]|((unsigned)r[1]<<8));
 return n12_lcd_input_observe(&s->input,id,r+11,r[10],tick,now);
}
/* Notify before accepting further RX data after a known gap/queue loss.
 * Retain user settings, not stale input or an in-progress INFO request.
 */
static inline void n12_lcd_service_loss(N12LcdService *s){
 if(!s)return;
 n12_lcd_input_reset(&s->input);
 n12_info_cancel(&s->lcd.info);
 s->can.phase=0;s->spi.phase=0;
}
/* Consume each event once (coalesced flags, no catch-up burst).
 * Both output candidates share the same composed snapshot on a joint event.
 * Mode bit7 pauses both stock schedules; cancel our INFO pulse on inhibit.
 * Missing aux blocks SPI independently. Qualification must cover base.
 * Returned mask is the ONLY authorization to inspect candidate fields.
 * No CAN/SPI transmission, no output queue, no assumed hardware ownership.
 */
typedef unsigned (*N12LcdOverlay)(N12LcdFrames *,void *);
static inline unsigned n12_lcd_service_event_overlay(N12LcdService *s,const N12LcdFrames *base,const uint8_t aux[3],uint32_t now,int qualified,int info_gate,uint8_t mode,int event10,int event50,N12LcdOutput *out,N12LcdOverlay overlay,void *ctx){
 if(!s)return 0;
 if(!qualified||!base){n12_lcd_service_loss(s);return 0;}
 n12_lcd_input_expire(&s->input,now);
 n12_info_step(&s->lcd.info,now,info_gate&&!(mode&0x80u));
 if(!out||(!event10&&!event50)||(mode&0x80u))return 0;
 N12LcdFrames snapshot;
 if(!n12_lcd_compose(&s->lcd,&s->input,base,&snapshot,now,1,info_gate,&out->layers))return 0;
 if(event50&&overlay)out->layers|=overlay(&snapshot,ctx);
 unsigned mask=0;
 if(event10){
  out->can_id=n12_lcd_schedule(&s->can,&snapshot,1,out->can_data);
  if(out->can_id)mask|=N12_LCD_EMIT_CAN;
 }
 if(n12_spi_event(&s->spi,&snapshot,aux,1,event50,mode,&out->spi))mask|=N12_LCD_EMIT_SPI;
 return mask;
}
static inline unsigned n12_lcd_service_event(N12LcdService *s,const N12LcdFrames *base,const uint8_t aux[3],uint32_t now,int qualified,int info_gate,uint8_t mode,int event10,int event50,N12LcdOutput *out){
 return n12_lcd_service_event_overlay(s,base,aux,now,qualified,info_gate,mode,event10,event50,out,0,0);
}
#endif
