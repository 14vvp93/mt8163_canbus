#include "n12_adc_keys.h"
#include "n12_stock_keys.h"
#include <assert.h>
#include <stdio.h>
static void check(N12AdcEvent e,unsigned valid,unsigned raw,unsigned marker){
 assert(e.valid==valid&&e.raw==raw&&e.marker==marker);
}
static void none(N12AdcEvent e){check(e,0,0,0);}
static void ticks(N12AdcKeys *s,unsigned selector,uint16_t sample,unsigned n){
 while(n--)none(n12_adc_keys_step(s,selector,sample));
}
int main(void){
 /* Independent interval oracle, including idle, lower edge and midpoint ties. */
 for(unsigned v=0;v<4096;v++){
  N12AdcKey a=n12_adc_classify(4,(uint16_t)v),b=n12_adc_classify(10,(uint16_t)v);
  unsigned ak=v>=3087?65535:v>=2464?2752:v>=1823?2176:v>=1219?1470:v>=752?969:v>=380?536:v>=112?225:65535;
  unsigned ar=v>=3087?0:v>=2464?0x16:v>=1823?0x11:v>=1219?0x12:v>=752?0x13:v>=380?0x14:v>=112?0x15:0;
  unsigned bk=v>=3495?65535:v>=2813?3188:v>=1932?2438:v>=713?1426:65535;
  unsigned br=v>=3495?0:v>=2813?0x31:v>=1932?0x30:v>=713?0x08:0;
  assert(a.key==ak&&a.raw==ar&&b.key==bk&&b.raw==br);
 }
 assert(n12_adc_classify(5,2000).key==N12_ADC_IDLE);
 assert(n12_adc_classify(4,4096).key==N12_ADC_IDLE);
 N12AdcKeys s;
 n12_adc_keys_init(&s);
 ticks(&s,4,4095,20);
 ticks(&s,4,2176,5);
 none(n12_adc_keys_step(&s,4,4096));
 none(n12_adc_keys_step(&s,5,2176));
 assert(s.channel4.countdown==1);
 ticks(&s,10,3188,5);
 check(n12_adc_keys_step(&s,10,3188),1,0x31,1);
 check(n12_adc_keys_step(&s,4,2176),1,0x11,1);
 assert(s.channel4.phase==1&&s.channel4.countdown==10);
 ticks(&s,4,2176,9);
 assert(s.channel4.phase==1);
 ticks(&s,4,2176,1);
 assert(s.channel4.phase==2&&s.channel4.countdown==100);
 ticks(&s,4,2176,99);
 check(n12_adc_keys_step(&s,4,2176),1,0x11,2);
 assert(s.channel4.phase==3&&s.channel4.countdown==10);
 ticks(&s,4,2176,9);
 check(n12_adc_keys_step(&s,4,2176),1,0x11,2);
 check(n12_adc_keys_step(&s,4,1470),1,0x11,0);
 /* Direct replacement preserves stock transition: saved new key, countdown 0. */
 check(n12_adc_keys_step(&s,4,1470),1,0x12,1);
 check(n12_adc_keys_step(&s,4,0),1,0x12,0);
 ticks(&s,4,4095,20);
 assert(s.channel10.phase==1&&s.channel10.countdown==10);
 check(n12_adc_keys_step(&s,10,4095),1,0x31,0);
 /* Noise before confirmation, short press, release in phases 1/2/3. */
 for(unsigned phase=1;phase<=3;phase++){
  n12_adc_keys_init(&s);
  ticks(&s,4,2176,4);ticks(&s,4,4095,1);
  ticks(&s,4,2176,5);
  check(n12_adc_keys_step(&s,4,2176),1,0x11,1);
  if(phase>=2)ticks(&s,4,2176,10);
  if(phase==3){ticks(&s,4,2176,99);check(n12_adc_keys_step(&s,4,2176),1,0x11,2);}
  assert(s.channel4.phase==phase);
  check(n12_adc_keys_step(&s,4,4095),1,0x11,0);
  ticks(&s,4,4095,5);
 }
 /* Callback markers are not identical to UART events: repeated identical
  * marker2 is suppressed by the existing 47B4 model. */
 n12_adc_keys_init(&s);
 N12StockKey previous={0};uint8_t ctl=0;
 ticks(&s,4,2176,5);
 N12AdcEvent e=n12_adc_keys_step(&s,4,2176);
 assert(n12_stock_key_route(&previous,e.raw,e.marker,1,0,&ctl)==N12_KEY_INFO&&ctl==8);
 ticks(&s,4,2176,109);
 e=n12_adc_keys_step(&s,4,2176);
 assert(e.valid&&e.marker==2);
 assert(n12_stock_key_route(&previous,e.raw,e.marker,1,0,&ctl)==N12_KEY_INFO&&ctl==8);
 ticks(&s,4,2176,9);
 e=n12_adc_keys_step(&s,4,2176);
 assert(e.valid&&e.marker==2);
 assert(n12_stock_key_route(&previous,e.raw,e.marker,1,0,&ctl)==N12_KEY_UNCHANGED);
 e=n12_adc_keys_step(&s,4,4095);
 assert(e.valid&&e.marker==0);
 assert(n12_stock_key_route(&previous,e.raw,e.marker,1,0,&ctl)==N12_KEY_INFO&&!ctl);
 n12_adc_keys_init(&s);
 assert(s.channel4.saved.key==N12_ADC_IDLE&&s.channel10.saved.key==N12_ADC_IDLE);
 ticks(&s,4,2176,5);
 check(n12_adc_keys_step(&s,4,2176),1,0x11,1);
 n12_adc_keys_init(&s);
 ticks(&s,4,4095,10);
 puts("ADC: 8192 classifications, debounce, hold, repeat, release, channel isolation and route passed");
}
