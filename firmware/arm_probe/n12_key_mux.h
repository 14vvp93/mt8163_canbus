#ifndef N12_KEY_MUX_H
#define N12_KEY_MUX_H
#include "n12_adc_keys.h"
#include "n12_stock_keys.h"
/* Isolated stock semantic model. No source arbitration or host overlay policy. */
typedef struct {uint8_t length,data[2];} N12KeyMessage;
typedef struct {
 N12AdcKeys adc;
 N12StockKey current,previous;
 uint8_t can_previous,control;
 uint16_t timer;
} N12KeyMux;
static inline void n12_key_mux_init(N12KeyMux *s){
 *s=(N12KeyMux){0};n12_adc_keys_init(&s->adc);
}
static inline N12KeyMessage n12_key_mux_can(N12KeyMux *s,const uint8_t *d,unsigned n){
 uint8_t raw;
 if(!n12_key470(d,n,&raw)||raw==s->can_previous)return (N12KeyMessage){0};
 s->can_previous=raw;return (N12KeyMessage){1,{raw,0}};
}
static inline N12KeyMessage n12_key_mux_callback(N12KeyMux *s,N12AdcEvent e,uint8_t gate,uint8_t inhibit){
 if(!e.valid)return (N12KeyMessage){0};
 s->current=(N12StockKey){e.marker?e.raw:0,e.marker};
 N12KeyRoute r=n12_stock_key_route(&s->previous,e.raw,e.marker,gate,inhibit,&s->control);
 return r==N12_KEY_UART?(N12KeyMessage){1,{s->current.raw,0}}:(N12KeyMessage){0};
}
static inline N12KeyMessage n12_key_mux_sample(N12KeyMux *s,unsigned selector,uint16_t sample,uint8_t gate,uint8_t inhibit){
 return n12_key_mux_callback(s,n12_adc_keys_step(&s->adc,selector,sample),gate,inhibit);
}
/* 4324 -> 437C -> 2DDC. Cold timer zero. No recovered initial arming path.
 * A nonzero timer may be explicitly supplied by an offline fixture. */
static inline N12KeyMessage n12_key_mux_timer(N12KeyMux *s,uint16_t elapsed){
 if(!s->timer)return (N12KeyMessage){0};
 if(s->timer>elapsed){s->timer-=elapsed;return (N12KeyMessage){0};}
 s->timer=0;
 if(!s->current.marker)return (N12KeyMessage){0};
 s->current.marker=2;s->timer=20;
 return (N12KeyMessage){2,{s->current.raw,2}};
}
#endif
