#include <assert.h>
#include "bk_pjcan_fields.h"
int main(void){
 BkState s;BkPjcanFields f;uint32_t limits[9]={0};
 bk_reset(&s);
 assert(bk_read_pjcan(&s,0,limits,&f)&&!f.fresh&&!f.coolant_valid);
 const unsigned ids[]={0x420,0x265,0x433,0x285,0x460};
 const unsigned lens[]={8,2,8,3,8};
 for(unsigned x=0;x<256;x++){
  for(unsigned i=0;i<5;i++){
   uint8_t r[20]={0};r[0]=(uint8_t)ids[i];r[1]=(uint8_t)(ids[i]>>8);r[10]=(uint8_t)lens[i];
   for(unsigned j=0;j<lens[i];j++)r[11+j]=(uint8_t)x;
   assert(bk_observe(&s,r,20,x));
  }
  assert(bk_read_pjcan(&s,x,limits,&f)&&f.fresh==0x5e);
  int c=(int)x-40;if(c>127)c-=256;
  assert(f.coolant_valid==(x!=255)&&f.coolant_c==(x==255?0:c));
  assert(f.indicator_state==((x>>5)&3)&&f.acc_nonzero==(x!=0));
  assert(f.body_flags==((x>>3)&31)&&f.body_sensor_bits==(x&3));
  assert(f.temp1_raw==x&&f.temp2_raw==x&&f.temp1_control==(x&1)&&f.temp2_control==(x&1));
  assert(f.restraint_bits==((x>>5)&3));
  assert(bk_read_pjcan(&s,x+1,limits,&f)&&!f.fresh&&!f.coolant_valid&&!f.restraint_bits&&!f.temp1_raw);
 }
 limits[0]=UINT32_MAX;assert(!bk_read_pjcan(&s,0,limits,&f));
 return 0;
}
