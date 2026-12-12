#ifndef N12_ADC_KEYS_H
#define N12_ADC_KEYS_H
#include <stdint.h>
/* Offline reconstruction: 46E4 classifier, 3DF4 phases, 3FB8 countdown.
 * Only the two selectors called by the recovered normal-mode path. */
#define N12_ADC_IDLE UINT16_C(0xffff)
typedef struct {uint16_t key;uint8_t raw;} N12AdcKey;
typedef struct {N12AdcKey saved;uint8_t phase,countdown;} N12AdcState;
typedef struct {N12AdcState channel4,channel10;} N12AdcKeys;
typedef struct {uint8_t valid,raw,marker;} N12AdcEvent;
static inline N12AdcKey n12_adc_classify(unsigned selector,uint16_t sample){
 static const N12AdcKey four[]={{3422,0},{2752,0x16},{2176,0x11},{1470,0x12},{969,0x13},{536,0x14},{225,0x15},{0,0}};
 static const N12AdcKey ten[]={{3803,0},{3188,0x31},{2438,0x30},{1426,0x08},{0,0}};
 const N12AdcKey *table=selector==4?four:selector==10?ten:0;
 if(table&&sample<=4095){
  for(unsigned i=0;table[i].key;i++)
   if(sample>=((unsigned)table[i].key+table[i+1].key)/2u)
    return i?table[i]:(N12AdcKey){N12_ADC_IDLE,0};
 }
 return (N12AdcKey){N12_ADC_IDLE,0};
}
static inline void n12_adc_keys_init(N12AdcKeys *s){
 *s=(N12AdcKeys){0};
 s->channel4.saved.key=N12_ADC_IDLE;
 s->channel10.saved.key=N12_ADC_IDLE;
}
/* One valid conversion = one selector-local tick, not elapsed wall time.
 * Reset explicitly on loss; invalid selector/sample does not advance time. */
static inline N12AdcEvent n12_adc_keys_step(N12AdcKeys *s,unsigned selector,uint16_t sample){
 N12AdcEvent event={0};
 if(!s||sample>4095)return event;
 N12AdcState *p=selector==4?&s->channel4:selector==10?&s->channel10:0;
 if(!p)return event;
 N12AdcKey current=n12_adc_classify(selector,sample);
 if(p->countdown)p->countdown--;
 if(!p->phase){
  if(current.key==N12_ADC_IDLE&&p->saved.key==N12_ADC_IDLE)return event;
  if(current.key!=p->saved.key){
   p->saved=current;p->countdown=5;
  }else if(!p->countdown){
   p->phase=1;p->countdown=10;
   event=(N12AdcEvent){1,current.raw,1};
  }
 }else if(p->phase<=3){
  if(current.key!=p->saved.key){
   event=(N12AdcEvent){1,p->saved.raw,0};
   p->phase=0;p->countdown=0;p->saved=current;
  }else if(!p->countdown){
   if(p->phase==1){p->phase=2;p->countdown=100;}
   else {p->phase=3;p->countdown=10;event=(N12AdcEvent){1,p->saved.raw,2};}
  }
 }else p->phase=0;
 return event;
}
#endif
