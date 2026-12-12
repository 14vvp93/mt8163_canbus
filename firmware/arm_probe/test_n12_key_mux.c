#include "n12_key_mux.h"
#include <assert.h>
#include <stdio.h>
static void msg(N12KeyMessage m,unsigned n,unsigned raw,unsigned marker){
 assert(m.length==n&&m.data[0]==raw&&m.data[1]==marker);
}
static void none(N12KeyMessage m){msg(m,0,0,0);}
int main(void){
 N12KeyMux s;uint8_t d[8]={0};
 n12_key_mux_init(&s);
 for(unsigned i=0;i<5;i++){
  none(n12_key_mux_sample(&s,4,2176,1,0));
  none(n12_key_mux_sample(&s,10,3188,1,0));
 }
 none(n12_key_mux_sample(&s,4,2176,1,0));
 assert(s.control==8&&s.previous.raw==0x11);
 msg(n12_key_mux_sample(&s,10,3188,1,0),1,0x31,0);
 assert(s.control==8&&s.previous.raw==0x31);
 /* CAN has separate history even when its raw code equals the ADC code. */
 d[6]=4;msg(n12_key_mux_can(&s,d,8),1,0x31,0);
 none(n12_key_mux_can(&s,d,8));
 msg(n12_key_mux_sample(&s,4,4095,1,0),1,0,0);
 assert(s.control==8&&s.adc.channel10.phase==1);
 none(n12_key_mux_sample(&s,10,4095,1,0));
 d[6]=0;msg(n12_key_mux_can(&s,d,8),1,0,0);
 /* Gate transitions alone do not replay a pair or reset the stored bit. */
 n12_key_mux_init(&s);
 none(n12_key_mux_callback(&s,(N12AdcEvent){1,0x11,1},1,0));
 none(n12_key_mux_callback(&s,(N12AdcEvent){1,0x11,1},0,0));
 assert(s.control==8);
 msg(n12_key_mux_callback(&s,(N12AdcEvent){1,0x11,0},0,0),1,0,0);
 assert(s.control==8);
 /* Timer remains dormant on ordinary press. */
 n12_key_mux_init(&s);
 msg(n12_key_mux_callback(&s,(N12AdcEvent){1,0x12,1},0,0),1,0x12,0);
 for(unsigned i=0;i<200;i++)none(n12_key_mux_timer(&s,1));
 assert(s.timer==0);
 /* Explicit fixture seed tests recovered expiry only, not initial arming. */
 s.timer=20;
 none(n12_key_mux_timer(&s,19));assert(s.timer==1);
 msg(n12_key_mux_timer(&s,1),2,0x12,2);
 assert(s.timer==20&&s.current.marker==2&&s.previous.marker==1);
 msg(n12_key_mux_callback(&s,(N12AdcEvent){1,0x12,2},0,0),1,0x12,0);
 assert(s.previous.marker==2);
 none(n12_key_mux_callback(&s,(N12AdcEvent){1,0x12,2},0,0));
 msg(n12_key_mux_timer(&s,20),2,0x12,2);
 msg(n12_key_mux_callback(&s,(N12AdcEvent){1,0x12,0},0,0),1,0,0);
 none(n12_key_mux_timer(&s,20));assert(!s.timer);
 /* Timer uses latest ADC pair, bypasses gate, leaves previous pair intact. */
 n12_key_mux_init(&s);
 none(n12_key_mux_callback(&s,(N12AdcEvent){1,0x11,1},1,0));
 s.timer=1;msg(n12_key_mux_timer(&s,1),2,0x11,2);
 assert(s.control==8&&s.previous.marker==1);
 puts("Key mux: independent CAN, shared ADC pair, gate and dormant timer passed");
}
