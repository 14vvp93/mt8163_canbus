#ifndef V0113_KEY_CONTROL_H
#define V0113_KEY_CONTROL_H
#include "n12_gesture.h"
typedef struct {
 N12Gesture gesture;
 uint8_t raw,forwarded,pulse,pending,gap,quarantine,accepted,label;
 uint32_t pulse_since,key_since;
} N12KeyControl;
typedef void (*N12KeyForward)(uint8_t,uint8_t);
static inline void n12_key_control_stop(N12KeyControl *s,N12KeyForward stock){
 if(s->forwarded)stock(s->forwarded,0);
 *s=(N12KeyControl){0};
 n12_gesture_cancel(&s->gesture);
}
static inline void n12_key_control_event(N12KeyControl *s,uint8_t raw,uint8_t marker,uint32_t now,int gate,N12KeyForward stock){
 if(!gate){n12_key_control_stop(s,stock);stock(raw,marker);return;}
 if(raw<0x11||raw>0x13){stock(raw,marker);return;}
 if(marker>2)return;
 if(s->quarantine){if(!marker && raw==s->quarantine){s->quarantine=0;s->gesture.blocked=0;}return;}
 if(marker && s->raw && s->raw!=raw){n12_key_control_stop(s,stock);return;}
 if(marker){
  if(!s->raw)s->key_since=now;
  s->raw=raw;
  if(!s->gesture.mode && raw!=0x11 && !s->gesture.blocked){
   stock(raw,marker);s->forwarded=raw;
  }
 }else{
  if(s->raw!=raw)return;
  s->raw=0;
  if(s->forwarded){stock(raw,0);s->forwarded=0;}
 }
 N12GestureAction a=n12_gesture_bk_step(&s->gesture,s->raw,now,1,1000,10000);
 if(a.action==N12_G_MEDIA && a.raw==0x11){stock(raw,1);stock(raw,0);}
 if(a.action==N12_G_ENTER)s->label=1;
 if(a.action==N12_G_EXIT){s->label=s->pulse=s->pending=s->gap=s->accepted=0;}
 if(a.action==N12_G_NEXT||a.action==N12_G_RESET){
  s->label=0;
  uint8_t p=a.action==N12_G_RESET?2:1;
  if(!s->pulse&&!s->gap){s->pulse=p;s->pulse_since=now;s->accepted=0;}
  else if(!s->pending)s->pending=p;
 }
}
/* Count only the first successful enqueue of the expected high/low phase.
 * This is software queue acceptance, not bus-level delivery/ACK. */
static inline void n12_key_control_delivery(N12KeyControl *s,uint32_t now){
 if((s->pulse||s->gap)&&!s->accepted){s->accepted=1;s->pulse_since=now;}
}
static inline int n12_key_control_tick(N12KeyControl *s,uint32_t now,int gate,N12KeyForward stock){
 if(!gate){n12_key_control_stop(s,stock);return 0;}
 if(s->quarantine)return 0;
 if(s->raw && (uint32_t)(now-s->key_since)>=5000u){
  uint8_t held=s->raw;n12_key_control_stop(s,stock);s->quarantine=held;return 0;
 }
 N12GestureAction a=n12_gesture_bk_step(&s->gesture,s->raw,now,1,1000,10000);
 if(a.action==N12_G_EXIT){s->label=s->pulse=s->pending=s->gap=s->accepted=0;return 0;}
 if((s->pulse||s->gap) && !s->accepted && (uint32_t)(now-s->pulse_since)>=400u){
  /* If high was queued, wait for a real neutral queue acceptance before rearming. */
  s->pulse=s->pending=s->accepted=0;
  return 0;
 }
 if(s->pulse && s->accepted && (uint32_t)(now-s->pulse_since)>=(s->pulse==2?1500u:200u)){
  s->pulse=0;s->gap=1;s->accepted=0;s->pulse_since=now;
 }
 if(s->gap && s->accepted && (uint32_t)(now-s->pulse_since)>=200u){
  s->gap=0;s->pulse=s->pending;s->pending=0;s->accepted=0;s->pulse_since=now;
 }
 return s->pulse!=0;
}
#endif
