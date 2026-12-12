#ifndef N12_QUALIFIED_KEYS_H
#define N12_QUALIFIED_KEYS_H
#include "n12_adapter_model.h"
#include "n12_adc_keys.h"
#include "n12_key_policy.h"
/* Optional level-only composition. Legacy adapter and stock key mux unchanged.
 * One foreground owner; caller supplies ordered, qualified inputs and handles
 * batch delivery. Do not mix legacy ADC API with this composition. */
typedef struct {
 N12AdapterModel core;
 N12AdcKeys samples;
 N12KeyPolicy keys;
} N12QualifiedKeys;
static inline void n12_qkeys_emit(N12StockBatch *b,N12KeyChanges c){
 for(unsigned i=0;i<c.count;i++)n12_stock_message(b,0x12,&c.raw[i],1);
}
static inline void n12_qkeys_init(N12QualifiedKeys *s,uint8_t sources){
 n12_adapter_init(&s->core);
 n12_adc_keys_init(&s->samples);
 n12_key_policy_init(&s->keys,sources);
}
static inline void n12_qkeys_qualify(N12QualifiedKeys *s,uint8_t a1){
 if(!s->core.qualified)n12_adapter_qualify(&s->core,a1);
}
/* Loss produces an abstract release for the caller, not a delivery guarantee. */
static inline void n12_qkeys_loss(N12QualifiedKeys *s,N12StockBatch *b){
 if(!s||!b)return;
 b->count=0;b->can3f0=0;
 n12_qkeys_emit(b,n12_key_policy_loss(&s->keys));
 n12_adc_keys_init(&s->samples);
 n12_adapter_loss(&s->core);
}
static inline int n12_qkeys_sync(N12QualifiedKeys *s,N12StockBatch *b){
 if(!s->core.qualified)return 0;
 if(s->core.stock.state.mode_ec&128u){
  n12_qkeys_emit(b,n12_key_policy_loss(&s->keys));
  n12_adc_keys_init(&s->samples);return 0;
 }
 n12_key_policy_gate(&s->keys,s->core.stock.state.seen401&&!s->core.stock.state.seen433);
 return 1;
}
static inline unsigned n12_qkeys_rx(N12QualifiedKeys *s,uint16_t id,const uint8_t *d,unsigned n,uint32_t tick,uint32_t now,N12StockBatch *b){
 if(!s||!b)return 0;
 unsigned flags=n12_adapter_rx(&s->core,id,d,n,tick,now,b);
 /* 470 can emit only one key message. Replace its delivery, not stock state.
  * Observe unchanged valid levels too, including after explicit source loss. */
 if(id==0x470){b->count=0;flags&=~N12_STOCK_KEY_CHANGE;}
 if(!n12_qkeys_sync(s,b))return flags;
 if(id==0x470&&(flags&N12_STOCK_ACCEPTED)){
  N12KeyChanges c=n12_key_policy_set(&s->keys,N12_KEY_SRC_CAN,s->core.stock.state.key470);
  n12_qkeys_emit(b,c);
  if(c.count)flags|=N12_STOCK_KEY_CHANGE;
 }
 return flags;
}
static inline void n12_qkeys_sample(N12QualifiedKeys *s,unsigned selector,uint16_t sample,N12StockBatch *b){
 if(!s||!b)return;
 b->count=0;b->can3f0=0;
 if(!n12_qkeys_sync(s,b))return;
 unsigned source=selector==4?N12_KEY_SRC_ADC4:selector==10?N12_KEY_SRC_ADC10:3;
 if(source>2||!(s->keys.enabled&(1u<<source)))return;
 N12AdcEvent e=n12_adc_keys_step(&s->samples,selector,sample);
 if(e.valid)n12_qkeys_emit(b,n12_key_policy_set(&s->keys,source,e.marker?e.raw:0));
}
static inline void n12_qkeys_source_loss(N12QualifiedKeys *s,unsigned source,N12StockBatch *b){
 if(!s||!b)return;
 b->count=0;b->can3f0=0;
 if(!n12_qkeys_sync(s,b)||source>2)return;
 N12AdcState idle={{N12_ADC_IDLE,0},0,0};
 if(source==N12_KEY_SRC_ADC4)s->samples.channel4=idle;
 if(source==N12_KEY_SRC_ADC10)s->samples.channel10=idle;
 n12_qkeys_emit(b,n12_key_policy_set(&s->keys,source,0));
}
static inline unsigned n12_qkeys_event(N12QualifiedKeys *s,const N12LcdFrames *base,const uint8_t aux[3],uint32_t now,int e10,int e50,unsigned events,N12StockBatch *b,N12LcdOutput *out){
 if(!s||!b)return 0;
 if(!s->core.qualified||!base){n12_qkeys_loss(s,b);return 0;}
 unsigned mask=n12_adapter_event(&s->core,base,aux,now,e10,e50,events,b,out);
 /* Inhibit produces no stock periodic messages, so cancellation fits batch. */
 if(!n12_qkeys_sync(s,b))return mask;
 /* INFO is a separate level contribution; never clear host/base bit. */
 if((mask&N12_LCD_EMIT_CAN)&&out->can_id==0x28f&&s->keys.info)
  out->can_data[4]|=8u;
 return mask;
}
#endif
