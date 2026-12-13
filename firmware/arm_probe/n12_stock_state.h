#ifndef N12_STOCK_STATE_H
#define N12_STOCK_STATE_H
#include "n12_stock_can.h"
#include "n12_lcd.h"
#include "n12_stock_keys.h"
/* Logical state, not a packed image of original RAM.
 * Caller owns initialization, freshness, scheduling and output delivery.
 */
typedef struct {
 uint8_t status_eb,status_ed,mode_ec;
 uint8_t seen285,seen401,seen433,seen3f3;
 uint8_t raw433_c2,raw433_cd;
 uint8_t uart31[6],uart40[8],stage40;
 uint8_t fields[10],key470,seen79d;
 uint8_t trip_unit,trip_byte;
 uint16_t trip_e8,trip_d6,trip_d8;
 uint8_t selector086,climate_a[4],climate_b[5],climate_raw;
 uint16_t raw086,scaled086;
 N12Stock445 records445;
} N12StockState;
enum {N12_STOCK_ACCEPTED=1,N12_STOCK_UART33=2,N12_STOCK_UART32=4,
 N12_STOCK_GPIO_SET=8,N12_STOCK_GPIO_CLEAR=16,N12_STOCK_KEY_CHANGE=32};
static inline unsigned n12_stock_observe(N12StockState *s,uint16_t id,const uint8_t *d,unsigned n){
 if(!s||!d||n>8)return 0;
 switch(id){
 case 0x086:{
  if(n<6)return 0;
  unsigned raw=((unsigned)d[3]<<12)|((unsigned)d[4]<<4)|(d[5]>>4);
  if(s->selector086==1){
   raw&=0x7fffu;
   if(raw>0x2000u){raw-=0x2000u;s->scaled086=(uint16_t)raw;}
  }else{
   raw&=0xffffu;
   s->scaled086=(uint16_t)(7744u-10u*raw);
  }
  s->raw086=(uint16_t)raw;
  break;
 }
 case 0x2a0:{
  if(n<4)return 0;
  unsigned fan=(d[3]>>3)&15u,t=10u*(d[1]>>4)+(d[1]&15u);
  unsigned airflow=((d[2]&5u)<<4)|((d[3]>>4)&8u);
  s->climate_a[1]=n12_climate_a1(s->climate_a[1],d);
  s->climate_b[0]=n12_stock_mask(s->climate_b[0],0x68u,
   ((d[0]&64u)?0u:32u)|((d[0]&16u)?8u:0u)|((d[0]&4u)?64u:0u));
  s->climate_a[2]=n12_stock_mask(s->climate_a[2],0x8fu,
   (fan?fan-1u:0u)|((d[0]&2u)?128u:0u));
  s->climate_a[0]=(d[0]&2u)?s->raw433_c2:fan?(uint8_t)t:0;
  s->climate_b[2]=(uint8_t)(fan?fan-1u:0u);
  switch(airflow){
  case 0x10:s->climate_b[1]=1;break;
  case 0x18:s->climate_b[1]=2;break;
  case 0x08:s->climate_b[1]=3;break;
  case 0x48:s->climate_b[1]=4;break;
  case 0x40:s->climate_b[1]=5;break;
  default:break;
  }
  s->climate_a[3]=(d[2]>>3)&7u;
  s->climate_b[3]=s->climate_b[4]=(uint8_t)(t>=60?t-60u:(d[2]&56u)?2u*t+227u:2u*t-30u);
  s->climate_raw=n12_setpoint_renderer_arg(d);
  break;
 }
 case 0x285:
  if(n<1)return 0;
  s->seen285=1;
  s->status_ed=n12_stock_mask(s->status_ed,128u,(d[0]&240u)>=64u?128u:0u);
  break;
 case 0x39e:
  if(n<3)return 0;
  if(!s->seen433)s->status_eb=n12_stock_mask(s->status_eb,4u,(d[2]>>5)&4u);
  break;
 case 0x401:
  /* Stock RX consumer zero-fills bytes beyond DLC before dispatch.
   * Presence is independent of B3; do not read absent payload bytes.
   * Keep DLC0 rejected as a conservative candidate policy. */
  if(!n)return 0;
  s->seen401=1;
  s->status_ed=n12_stock_mask(s->status_ed,64u,n>=4?(d[3]&2u)<<5:0u);
  break;
 case 0x433:
  if(n<7)return 0;
  s->seen433=1;
  s->uart40[0]=n12_stock_mask(s->uart40[0],240u,d[0]);
  s->raw433_c2=(uint8_t)(((unsigned)d[5]<<6)+(d[6]>>2)+40u);
  s->raw433_cd=(uint8_t)(((unsigned)d[5]<<6)+2u*(d[6]>>2)-40u);
  s->status_eb=n12_stock_mask(s->status_eb,4u,(d[3]&2u)<<1);
  break;
 case 0x400:
  if(n!=8)return 0;
  s->trip_unit=d[0]&1u;s->trip_byte=d[1];
  s->trip_e8=(uint16_t)(((d[2]&63u)<<8)|d[3]);
  s->trip_d6=(uint16_t)(((d[4]&63u)<<8)|d[5]);
  s->trip_d8=(uint16_t)(((d[6]&7u)<<8)|d[7]);
  s->uart40[0]=n12_stock_mask(s->uart40[0],1u,d[0]);
  for(unsigned i=1;i<8;i++)s->uart40[i]=d[i];
  s->uart40[4]&=31u;s->uart40[6]&=7u;
  break;
 case 0x3f3:
  if(!n12_stock_3f3(s->uart31,d,n))return 0;
  if(!s->seen3f3)s->seen3f3=1;
  break;
 case 0x43e:
  if(n<6)return 0;
  s->uart40[0]=n12_status43e(s->uart40[0],d[4],d[5]);
  s->stage40=s->uart40[0];
  break;
 case 0x445:
  if(n<3)return 0;
  return N12_STOCK_ACCEPTED|(n12_stock_445(&s->records445,d,n)<<1);
 case 0x482:
  if(!n12_stock_482(s->fields,d,n))return 0;
  break;
 case 0x48b:
  if(!n12_stock_48b(s->fields,d,n))return 0;
  break;
 case 0x470:{
  uint8_t raw;
  if(!n12_key470(d,n,&raw))return 0;
  unsigned changed=raw!=s->key470?N12_STOCK_KEY_CHANGE:0u;
  s->key470=raw;
  return N12_STOCK_ACCEPTED|changed;
 }
 case 0x79d:
  if(n<2)return 0;
  s->seen79d|=1u;
  if(s->mode_ec&128u)break;
  s->status_eb=n12_stock_mask(s->status_eb,15u,((d[0]&1u)<<3)|(d[0]&6u)|((d[0]>>6)&1u));
  return N12_STOCK_ACCEPTED|((d[0]&4u)?N12_STOCK_GPIO_SET:N12_STOCK_GPIO_CLEAR);
 case 0x7ff:break;
 default:return 0;
 }
 return N12_STOCK_ACCEPTED;
}
#endif
