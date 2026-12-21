#ifndef V0113_KEY_CONTROL_H
#define V0113_KEY_CONTROL_H
#include "n12_gesture.h"
typedef struct {
 N12Gesture gesture;
 uint8_t raw,forwarded,quarantine;
 uint32_t key_since;
} N12KeyControl;
typedef void (*N12KeyForward)(uint8_t,uint8_t);
static inline void n12_key_control_stop(N12KeyControl *s,N12KeyForward stock){
 if(s->forwarded)stock(s->forwarded,0);
 *s=(N12KeyControl){0};
 n12_gesture_cancel(&s->gesture);
}
/* Gesture recognition only; the foreground INFO owner handles all CAN timing. */
static inline uint8_t n12_key_control_event(N12KeyControl *s,uint8_t raw,uint8_t marker,uint32_t now,int gate,N12KeyForward stock){
 if(!gate){n12_key_control_stop(s,stock);stock(raw,marker);return 0;}
 if(raw<0x11||raw>0x13){stock(raw,marker);return 0;}
 if(marker>2)return 0;
 if(s->quarantine){if(!marker && raw==s->quarantine){s->quarantine=0;s->gesture.blocked=0;}return 0;}
 if(marker && s->raw && s->raw!=raw){n12_key_control_stop(s,stock);return 0;}
 if(marker){
  if(!s->raw)s->key_since=now;
  s->raw=raw;
  if(!s->gesture.mode && raw!=0x11 && !s->gesture.blocked){
   stock(raw,marker);s->forwarded=raw;
  }
 }else{
  if(s->raw!=raw)return 0;
  s->raw=0;
  if(s->forwarded){stock(raw,0);s->forwarded=0;}
 }
 N12GestureAction a=n12_gesture_bk_step(&s->gesture,s->raw,now,1,1000,10000);
 if(a.action==N12_G_MEDIA && a.raw==0x11){stock(raw,1);stock(raw,0);}
 return a.action;
}
static inline void n12_key_control_tick(N12KeyControl *s,uint32_t now,int gate,N12KeyForward stock){
 if(!gate){n12_key_control_stop(s,stock);return;}
 if(s->quarantine)return;
 if(s->raw && (uint32_t)(now-s->key_since)>=5000u){
  uint8_t held=s->raw;n12_key_control_stop(s,stock);s->quarantine=held;return;
 }
 (void)n12_gesture_bk_step(&s->gesture,s->raw,now,1,1000,10000);
}
#endif
