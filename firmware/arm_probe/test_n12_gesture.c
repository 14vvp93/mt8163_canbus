#include "n12_gesture.h"
#include <assert.h>
#include <stdio.h>
static unsigned step(N12Gesture *s,unsigned raw,uint32_t t,int gate){
 return n12_gesture_step(s,(uint8_t)raw,t,gate,1000,5000).action;
}
int main(void){
 N12Gesture s={0};
 for(unsigned age=0;age<2000;age++){
  s=(N12Gesture){0};assert(!step(&s,0x11,UINT32_MAX-100,1));
  assert(!step(&s,0x11,UINT32_MAX-100+age,1));
  assert(step(&s,0,UINT32_MAX-100+age,1)==(age>=1000?N12_G_ENTER:N12_G_MEDIA));
  assert(s.mode==(age>=1000));
 }
 s=(N12Gesture){0};
 assert(!step(&s,0x11,0,1)&&step(&s,0,1000,1)==N12_G_ENTER);
 assert(!step(&s,0x12,1100,1)&&step(&s,0,1200,1)==N12_G_PREV);
 assert(!step(&s,0x13,1300,1)&&step(&s,0,1400,1)==N12_G_NEXT);
 assert(!step(&s,0x13,1500,1)&&step(&s,0,2500,1)==N12_G_RESET);
 assert(!step(&s,0x14,2600,1)&&step(&s,0,2700,1)==N12_G_MEDIA);
 assert(!step(&s,0,7699,1)&&step(&s,0,7700,1)==N12_G_EXIT);
 assert(!step(&s,0x11,8000,1)&&!step(&s,0x11,9000,0));
 assert(!step(&s,0x11,9100,1)&&!step(&s,0,9200,1));
 assert(!step(&s,0x11,9300,1)&&step(&s,0,10300,1)==N12_G_ENTER);
 assert(!step(&s,0x12,10400,1)&&!step(&s,0x13,10500,1)&&!s.mode);
 assert(!step(&s,0,10600,1));
 /* Continuous held samples must not revive a press after full wrap. */
 for(unsigned raw=0x11;raw<=0x16;raw++){
  s=(N12Gesture){0};
  assert(!step(&s,raw,10,1));
  assert(!step(&s,raw,10+UINT32_MAX/2u,1)&&s.held==raw);
  assert(!step(&s,raw,11+UINT32_MAX/2u,1)&&s.blocked&&!s.held);
  assert(!step(&s,raw,9,1)&&s.blocked);
  assert(!step(&s,0,10,1)&&!s.blocked);
  assert(!step(&s,raw,11,1)&&step(&s,0,12,1)==N12_G_MEDIA);
 }
 /* Approved BK policy: exercise both sides of every hold boundary. */
 for(unsigned key=0x11;key<=0x16;key++){
  for(unsigned age=0;age<2000;age++){
   for(unsigned mode=0;mode<2;mode++){
    s=(N12Gesture){0};s.mode=(uint8_t)mode;
    assert(!n12_gesture_bk_step(&s,key,0,1,1000,5000).action);
    unsigned expected=N12_G_NONE;
    if(key==0x11&&mode)expected=age<1000?N12_G_EXIT:N12_G_NONE;
    else if(key==0x11&&age>=1000)expected=N12_G_ENTER;
    else if(!mode||key>0x13)expected=N12_G_MEDIA;
    else if(key==0x12)expected=age>=1000?N12_G_CLOCK_LONG:N12_G_PREV;
    else if(key==0x13)expected=age>=1000?N12_G_RESET:N12_G_NEXT;
    N12GestureAction a=n12_gesture_bk_step(&s,0,age,1,1000,5000);
    assert(a.action==expected);
    assert(a.raw==(expected==N12_G_MEDIA?key:0));
    assert(s.mode==(expected==N12_G_ENTER?1u:expected==N12_G_EXIT?0u:mode));
   }
  }
 }
 puts("BK gesture: 24000 policy cases passed");
 puts("Gesture: 2000 hold boundaries, wrap, mode, actions, timeout and loss passed");
}
