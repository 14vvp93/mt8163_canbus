#include "bk_raw_signals.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 BkState s;uint32_t limits[9]={0};BkRawSignals out;
 bk_reset(&s);
 for(unsigned x=0;x<65536;x++){
  uint8_t r[20]={0};r[10]=8;
  uint32_t t=UINT32_MAX-20u+x;
  r[0]=1;r[1]=2;r[13]=(uint8_t)(x>>8);r[14]=(uint8_t)x;
  assert(bk_observe(&s,r,20,t));
  r[0]=0x20;r[1]=4;r[11]=(uint8_t)x;r[12]=(uint8_t)(x>>8);r[13]=(uint8_t)(x^255u);
  assert(bk_observe(&s,r,20,t));
  r[0]=0x33;r[11]=(uint8_t)x;r[13]=(uint8_t)(x>>8);r[14]=(uint8_t)x;r[15]=(uint8_t)(x>>8);r[18]=(uint8_t)(x^255u);
  assert(bk_observe(&s,r,20,t));
  assert(bk_raw_signals(&s,t,limits,&out)&&out.fresh==11);
  assert(out.engine_word2==x&&out.coolant_byte==(uint8_t)x&&out.distance_candidate_byte==(uint8_t)(x>>8)&&out.fuel_counter==(uint8_t)(x^255u));
  assert(out.door_mask==(x&240u)&&out.body_b2==(uint8_t)(x>>8)&&out.body_b3==(uint8_t)x&&out.body_b4==(uint8_t)(x>>8)&&out.body_b7==(uint8_t)(x^255u));
  assert(bk_raw_signals(&s,t+1,limits,&out)&&!out.fresh&&!out.engine_word2&&!out.door_mask&&!out.body_b4&&!out.fuel_counter);
 }
 limits[0]=UINT32_MAX;assert(!bk_raw_signals(&s,0,limits,&out));
 puts("BK raw signals: 65536 input patterns, freshness and wrap");
}
