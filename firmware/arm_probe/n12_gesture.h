#ifndef N12_GESTURE_H
#define N12_GESTURE_H
#include <stdint.h>
/* Offline action recognizer. Raw mapping is explicit, not physical proof.
 * Called with debounced source-local level and monotonic tick. No I/O. */
enum {N12_G_NONE,N12_G_MEDIA,N12_G_ENTER,N12_G_EXIT,N12_G_NEXT,N12_G_PREV,N12_G_RESET,N12_G_CLOCK_LONG};
typedef struct {uint8_t action,raw;} N12GestureAction;
typedef struct {uint32_t since,last;uint8_t held,mode,blocked;} N12Gesture;
static inline void n12_gesture_cancel(N12Gesture *s){*s=(N12Gesture){0};s->blocked=1;}
static inline N12GestureAction n12_gesture_step_policy(N12Gesture *s,uint8_t raw,uint32_t now,int gate,uint32_t hold,uint32_t idle,int bk_policy){
 N12GestureAction out={0};
 if(!gate||!hold||hold>UINT32_MAX/2u||(!idle&&!bk_policy)||idle>UINT32_MAX/2u){
  n12_gesture_cancel(s);return out;
 }
 if(s->blocked){if(!raw)s->blocked=0;return out;}
 if(s->held){
  if((uint32_t)(now-s->since)>UINT32_MAX/2u){n12_gesture_cancel(s);return out;}
  if(raw==s->held){
   if(bk_policy && raw==0x11 && !s->mode && (uint32_t)(now-s->since)>=hold){s->mode=1;s->last=now;out.action=N12_G_ENTER;}
   return out;
  }
  if(raw){n12_gesture_cancel(s);return out;}
  uint8_t key=s->held;s->held=0;
  uint32_t age=now-s->since;
  int long_press=age>=hold;
  s->last=now;
  if(key==0x11&&bk_policy&&s->mode){
   if(!long_press){s->mode=0;out.action=N12_G_EXIT;}
  }else if(key==0x11&&long_press){s->mode=!s->mode;out.action=s->mode?N12_G_ENTER:N12_G_EXIT;}
  else if(s->mode&&bk_policy&&key==0x12){out.action=long_press?N12_G_CLOCK_LONG:N12_G_PREV;}
  else if(s->mode&&bk_policy&&key==0x13){out.action=long_press?N12_G_RESET:N12_G_NEXT;}
  else if(s->mode&&key==0x12&&!long_press)out.action=N12_G_PREV;
  else if(s->mode&&key==0x13)out.action=long_press?N12_G_RESET:N12_G_NEXT;
  else if(!s->mode||key>0x13){out.action=N12_G_MEDIA;out.raw=key;}
  return out;
 }
 if(s->mode&&idle&&(uint32_t)(now-s->last)>=idle){s->mode=0;out.action=N12_G_EXIT;}
 if(raw>=0x11&&raw<=0x16){s->held=raw;s->since=now;}
 return out;
}
static inline N12GestureAction n12_gesture_step(N12Gesture *s,uint8_t raw,uint32_t now,int gate,uint32_t hold,uint32_t idle){
 return n12_gesture_step_policy(s,raw,now,gate,hold,idle,0);
}
static inline N12GestureAction n12_gesture_bk_step(N12Gesture *s,uint8_t raw,uint32_t now,int gate,uint32_t hold,uint32_t idle){
 return n12_gesture_step_policy(s,raw,now,gate,hold,idle,1);
}
#endif
