#ifndef N12_QUALIFIED_KEYS_H
#define N12_QUALIFIED_KEYS_H
#include "n12_adapter_model.h"
#include "n12_adc_keys.h"
#include "n12_key_policy.h"
/* Full research remains the default for existing evidence and tests.
 * Explicit core-only build excludes integrated gesture/pulse/local routes.
 * All translation units sharing state must use the same profile. */
#ifndef N12_CORE_ONLY
#define N12_CORE_ONLY 0
#endif
#if N12_CORE_ONLY != 0 && N12_CORE_ONLY != 1
#error "N12_CORE_ONLY must be 0 or 1"
#endif
#if !N12_CORE_ONLY
#include "n12_gesture.h"
#include "n12_info_pulse.h"
#include "n12_local_clock.h"
#endif
/* Optional level-only composition. Legacy adapter and stock key mux unchanged.
 * One foreground owner; caller supplies ordered, qualified inputs and handles
 * batch delivery. Do not mix legacy ADC API with this composition. */
typedef struct {
 N12AdapterModel core;
 N12AdcKeys samples;
 N12KeyPolicy keys;
#if !N12_CORE_ONLY
 N12Gesture gesture;
 uint32_t gesture_hold,gesture_idle;
 N12GestureAction gesture_action;
 uint8_t gesture_exclusive,pulse_enabled,gesture_bk_policy;
 N12InfoPulse pulse;
 N12LocalControl local;
 N12LocalClock clock;
#endif
} N12QualifiedKeys;
static inline void n12_qkeys_emit(N12StockBatch *b,N12KeyChanges c){
 for(unsigned i=0;i<c.count;i++)n12_stock_message(b,0x12,&c.raw[i],1);
}
static inline void n12_qkeys_init(N12QualifiedKeys *s,uint8_t sources){
 n12_adapter_init(&s->core);
 n12_adc_keys_init(&s->samples);
 n12_key_policy_init(&s->keys,sources);
#if !N12_CORE_ONLY
 s->gesture=(N12Gesture){0};s->gesture_hold=s->gesture_idle=0;s->gesture_action=(N12GestureAction){0};s->gesture_exclusive=0;s->pulse_enabled=0;s->gesture_bk_policy=0;n12_pulse_reset(&s->pulse);s->local=(N12LocalControl){0};s->clock=(N12LocalClock){0};
#endif
}
static inline void n12_qkeys_qualify(N12QualifiedKeys *s,uint8_t a1){
 if(!s->core.qualified)n12_adapter_qualify(&s->core,a1);
}
#if !N12_CORE_ONLY
/* Diagnostic shadow recognizer: never changes UART key delivery or INFO.
 * Configure only with neutral ADC4; explicit opt-in each session.
 * Latest action is a one-entry diagnostic mailbox, not a command queue. */
static inline int n12_qkeys_gesture_config(N12QualifiedKeys *s,uint32_t hold,uint32_t idle){
 if(!s||s->gesture_exclusive||!s->core.qualified||!(s->keys.enabled&2u)||s->keys.held[1]||
    !hold||!idle||hold>UINT32_MAX/2u||idle>UINT32_MAX/2u)return 0;
 n12_gesture_cancel(&s->gesture);
 s->gesture_bk_policy=0;s->gesture_hold=hold;s->gesture_idle=idle;s->gesture_action=(N12GestureAction){0};return 1;
}
/* Only explicit candidate ownership, after 433 has closed native MODE
 * routing. Require sole ADC4 source to avoid overlapping UART levels. */
static inline int n12_qkeys_gesture_exclusive(N12QualifiedKeys *s,uint32_t hold,uint32_t idle){
 if(!s||s->keys.enabled!=2u||s->keys.active||!s->core.stock.state.seen433||
    !n12_adapter_host_gate(&s->core)||!n12_qkeys_gesture_config(s,hold,idle))return 0;
 s->gesture_exclusive=1;return 1;
}
/* Approved BK policy, explicit opt-in at neutral configuration boundary. */
static inline int n12_qkeys_gesture_bk_config(N12QualifiedKeys *s,uint32_t hold,uint32_t idle){
 if(!n12_qkeys_gesture_config(s,hold,idle))return 0;
 s->gesture_bk_policy=1;return 1;
}
/* Explicit second opt-in; only NEXT is mapped to an offline pulse. */
static inline int n12_qkeys_pulse_enable(N12QualifiedKeys *s){
 if(!s||s->core.local_owner||!s->gesture_exclusive||s->keys.held[1]||!n12_adapter_host_gate(&s->core)||
    s->core.display.lcd.info.duration||s->pulse.phase)return 0;
 s->pulse_enabled=1;return 1;
}
/* Select local route only at a neutral, inactive session boundary. */
static inline int n12_qkeys_local_enable(N12QualifiedKeys *s){
 if(!s||!s->gesture_exclusive||s->pulse_enabled||s->keys.held[1]||
    s->gesture.mode||s->core.display.lcd.info.duration||!n12_adapter_host_gate(&s->core))return 0;
 s->core.local_owner=1;s->local=(N12LocalControl){0};s->clock=(N12LocalClock){0};
 s->gesture_action=(N12GestureAction){0};return 1;
}
static inline void n12_qkeys_gesture_cancel(N12QualifiedKeys *s){
 n12_gesture_cancel(&s->gesture);s->gesture_action=(N12GestureAction){0};n12_pulse_cancel(&s->pulse);s->local=(N12LocalControl){0};s->clock=(N12LocalClock){0};
}
/* Return only the newly recognized edge. Keep the diagnostic mailbox
 * for observers, never use retained diagnostics as a command queue. */
static inline N12GestureAction n12_qkeys_gesture_tick(N12QualifiedKeys *s,uint32_t now){
 N12GestureAction a={0};
 if(!s->gesture_hold)return a;
 if(!n12_adapter_host_gate(&s->core)){n12_qkeys_gesture_cancel(s);return a;}
 a=n12_gesture_step_policy(&s->gesture,s->keys.held[1],now,1,s->gesture_hold,s->gesture_idle,s->gesture_bk_policy);
 if(a.action){
  if(s->core.local_owner&&n12_local_action(&s->local,a,1))return (N12GestureAction){0};
  s->gesture_action=a;
 }
 return a;
}
static inline N12GestureAction n12_qkeys_gesture_take(N12QualifiedKeys *s){
 N12GestureAction a=s->gesture_action;s->gesture_action=(N12GestureAction){0};return a;
}
#endif
/* Loss produces an abstract release for the caller, not a delivery guarantee. */
static inline void n12_qkeys_loss(N12QualifiedKeys *s,N12StockBatch *b){
 if(!s||!b)return;
 b->count=0;b->can3f0=0;
 n12_qkeys_emit(b,n12_key_policy_loss(&s->keys));
 n12_adc_keys_init(&s->samples);
 n12_adapter_loss(&s->core);
#if !N12_CORE_ONLY
 n12_qkeys_gesture_cancel(s);s->gesture_hold=s->gesture_idle=0;s->gesture_exclusive=0;s->pulse_enabled=0;s->gesture_bk_policy=0;
#endif
}
static inline int n12_qkeys_sync(N12QualifiedKeys *s,N12StockBatch *b){
 if(!s->core.qualified)return 0;
 if(s->core.stock.state.mode_ec&128u){
  n12_qkeys_emit(b,n12_key_policy_loss(&s->keys));
  n12_adc_keys_init(&s->samples);
#if !N12_CORE_ONLY
  n12_qkeys_gesture_cancel(s);
#endif
  return 0;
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
 if(e.valid){
  uint8_t raw=e.marker?e.raw:0;
#if !N12_CORE_ONLY
  if(s->gesture_exclusive&&source==N12_KEY_SRC_ADC4){
   /* Track physical level for freshness checks, not UART ownership. */
   s->keys.held[1]=raw;
  }else
#endif
  n12_qkeys_emit(b,n12_key_policy_set(&s->keys,source,raw));
 }
}
static inline void n12_qkeys_source_loss(N12QualifiedKeys *s,unsigned source,N12StockBatch *b){
 if(!s||!b)return;
 b->count=0;b->can3f0=0;
 if(!n12_qkeys_sync(s,b)||source>2)return;
 N12AdcState idle={{N12_ADC_IDLE,0},0,0};
 if(source==N12_KEY_SRC_ADC4){
  s->samples.channel4=idle;
#if !N12_CORE_ONLY
  n12_qkeys_gesture_cancel(s);
  if(s->gesture_exclusive){s->keys.held[1]=0;return;}
#endif
 }
 if(source==N12_KEY_SRC_ADC10)s->samples.channel10=idle;
 n12_qkeys_emit(b,n12_key_policy_set(&s->keys,source,0));
}
static inline unsigned n12_qkeys_event_overlay(N12QualifiedKeys *s,const N12LcdFrames *base,const uint8_t aux[3],uint32_t now,int e10,int e50,unsigned events,N12StockBatch *b,N12LcdOutput *out,N12LcdOverlay overlay,void *ctx){
 if(!s||!b)return 0;
 if(!s->core.qualified||!base){n12_qkeys_loss(s,b);return 0;}
 unsigned mask=n12_adapter_event_overlay(&s->core,base,aux,now,e10,e50,events,b,out,overlay,ctx);
 /* Inhibit produces no stock periodic messages, so cancellation fits batch. */
 if(!n12_qkeys_sync(s,b))return mask;
 /* INFO is a separate level contribution; never clear host/base bit. */
 if((mask&N12_LCD_EMIT_CAN)&&out->can_id==0x28f&&s->keys.info)
  out->can_data[4]|=8u;
 return mask;
}
static inline unsigned n12_qkeys_event(N12QualifiedKeys *s,const N12LcdFrames *base,const uint8_t aux[3],uint32_t now,int e10,int e50,unsigned events,N12StockBatch *b,N12LcdOutput *out){
 return n12_qkeys_event_overlay(s,base,aux,now,e10,e50,events,b,out,0,0);
}
#endif
