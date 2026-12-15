#ifndef N12_ADAPTER_MODEL_H
#define N12_ADAPTER_MODEL_H
#include "n12_stock_service.h"
#include "n12_lcd_service.h"
/* Qualified foreground composition, not a hardware driver.
 * Separate stock ADC INFO level from experimental timed host INFO pulse.
 */
typedef struct {
 N12StockService stock;
 N12LcdService display;
 N12StockKey adc;
 uint8_t adc_info,adc_owned,qualified,host_info_independent,local_owner;
} N12AdapterModel;
static inline void n12_adapter_init(N12AdapterModel *s){
 *s=(N12AdapterModel){0};
 n12_stock_service_init(&s->stock);
}
static inline void n12_adapter_loss(N12AdapterModel *s){
 n12_stock_service_init(&s->stock);
 n12_lcd_service_loss(&s->display);
 s->adc=(N12StockKey){0};s->adc_info=0;s->adc_owned=0;s->qualified=0;s->host_info_independent=0;s->local_owner=0;
}
/* Explicit qualification and A1 history seed required after loss. */
static inline void n12_adapter_qualify(N12AdapterModel *s,uint8_t a1){
 s->qualified=1;n12_lcd_input_seed(&s->display.input,a1);
 s->stock.state.climate_a[1]=a1;
}
static inline unsigned n12_adapter_rx(N12AdapterModel *s,uint16_t id,const uint8_t *d,unsigned n,uint32_t tick,uint32_t now,N12StockBatch *b){
 if(!s||!b)return 0;
 b->count=0;b->can3f0=0;
 if(!s->qualified||!d||(uint32_t)(now-tick)>N12_LCD_MAX_AGE)return 0;
 if(id==0x2a0||id==0x433){
  if(!n12_lcd_input_observe(&s->display.input,id,d,n,tick,now))return 0;
 }
 return n12_stock_service_rx(&s->stock,id,d,n,b);
}
/* Distinct stock gates: UART06 checks CF only; ADC47B4 also checks D0.
 * Explicit opt-in for the timed host candidate; no UART command dispatch.
 * Default retains the existing conservative combined gate. */
static inline int n12_adapter_host_gate(const N12AdapterModel *s){
 return s->qualified&&s->stock.state.seen401&&
  (!s->stock.state.seen433||s->host_info_independent)&&!(s->stock.state.mode_ec&128u);
}
static inline int n12_adapter_host_info_policy(N12AdapterModel *s,int independent){
 if(!s||s->display.lcd.info.duration)return 0;
 s->host_info_independent=independent!=0;return 1;
}
static inline int n12_adapter_host_info_start(N12AdapterModel *s,uint32_t now,int reset){
 return s&&!s->local_owner&&n12_info_start(&s->display.lcd.info,now,reset,n12_adapter_host_gate(s));
}
/* Caller supplies qualified ADC raw/marker event; no analog sampling here. */
static inline N12KeyRoute n12_adapter_adc(N12AdapterModel *s,uint8_t raw,uint8_t marker,N12StockBatch *b){
 if(!s||!b)return N12_KEY_UNCHANGED;
 b->count=0;b->can3f0=0;
 if(!s->qualified||(s->stock.state.mode_ec&128u))return N12_KEY_UNCHANGED;
 N12KeyRoute r=n12_stock_key_route(&s->adc,raw,marker,s->stock.state.seen401,s->stock.state.seen433,&s->adc_info);
 if(r==N12_KEY_INFO)s->adc_owned=1;
 if(r==N12_KEY_UART)n12_stock_message(b,0x12,&s->adc.raw,1);
 return r;
}
static inline unsigned n12_adapter_event_overlay(N12AdapterModel *s,const N12LcdFrames *base,const uint8_t aux[3],uint32_t now,int e10,int e50,unsigned events,N12StockBatch *b,N12LcdOutput *out,N12LcdOverlay overlay,void *ctx){
 if(!s||!b)return 0;
 b->count=0;b->can3f0=0;
 if(!s->qualified||!base){n12_adapter_loss(s);return 0;}
 n12_stock_service_event(&s->stock,events,b);
 unsigned gate=s->stock.state.seen401&&!s->stock.state.seen433;
 if(!gate||(s->stock.state.mode_ec&128u)){s->adc_owned=0;s->adc_info=0;s->adc=(N12StockKey){0};}
 unsigned mask=n12_lcd_service_event_overlay(&s->display,base,aux,now,1,n12_adapter_host_gate(s),s->stock.state.mode_ec,e10,e50,out,overlay,ctx);
 /* Stock level has priority only after explicit routed ADC event.
  * Apply after host overlay to the actual CAN candidate, not base. */
 if((mask&N12_LCD_EMIT_CAN)&&out->can_id==0x28f&&gate&&s->adc_owned&&!s->display.lcd.info.duration)
  out->can_data[4]=n12_stock_mask(out->can_data[4],8u,s->adc_info);
 return mask;
}
static inline unsigned n12_adapter_event(N12AdapterModel *s,const N12LcdFrames *base,const uint8_t aux[3],uint32_t now,int e10,int e50,unsigned events,N12StockBatch *b,N12LcdOutput *out){
 return n12_adapter_event_overlay(s,base,aux,now,e10,e50,events,b,out,0,0);
}
#endif
