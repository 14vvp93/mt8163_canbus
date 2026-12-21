#include "first_update.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void frame(uint8_t *r,unsigned id,unsigned len){
 memset(r,0,20);r[0]=(uint8_t)id;r[1]=(uint8_t)(id>>8);r[10]=(uint8_t)len;
}
int main(void){
 N12FirstUpdate s;
 N12FirstSnapshot out;
 uint8_t r[20],copy[20];
 uint32_t limits[9]={0};
 unsigned accepts=0;
 assert(n12_first_abi()==1);
 n12_first_reset(&s);
 assert(n12_first_read(&s,0,limits,0,&out)&&!out.vehicle.fresh&&!out.body.fresh);
 /* All standard IDs, DLC nibble and IDE/RTR combinations; exact input preservation. */
 for(unsigned id=0;id<2048;id++)for(unsigned dlc=0;dlc<16;dlc++)for(unsigned flags=0;flags<4;flags++){
  frame(r,id,dlc);r[8]=(uint8_t)(flags&1u);r[9]=(uint8_t)(flags>>1);
  memcpy(copy,r,sizeof r);
  int expected=0;
  if(!flags)switch(id){
   case 0x201:case 0x420:case 0x433:case 0x400:case 0x460: expected=dlc==8;break;
   case 0x265:expected=dlc==2;break;
   case 0x285:expected=dlc==3;break;
   case 0x2A0:expected=dlc==4;break;
   case 0x295:expected=dlc==7;break;
   case 0x43E:expected=dlc>=6&&dlc<=8;break;
   default:break;
  }
  int got=n12_first_observe(&s,r,20,0);assert(got==expected);
  assert(!memcmp(r,copy,20));accepts+=(unsigned)got;
 }
 assert(accepts==12);
 n12_first_reset(&s);
 frame(r,0x201,8);r[11]=1;r[12]=2;r[13]=3;r[14]=4;r[15]=5;r[16]=6;
 assert(n12_first_observe(&s,r,20,UINT32_MAX-2u));
 frame(r,0x433,8);r[11]=0x80;
 assert(n12_first_observe(&s,r,20,UINT32_MAX-1u));
 frame(r,0x43e,6);r[15]=0x20;
 assert(n12_first_observe(&s,r,20,0));
 for(unsigned i=0;i<9;i++)limits[i]=3;
 assert(n12_first_read(&s,0,limits,3,&out));
 assert((out.vehicle.fresh&9)==9&&out.vehicle.fields.rpm_raw==258);
 assert(out.raw.engine_word2==772&&out.body.fresh==3&&out.body.disagreement);
 assert(n12_first_read(&s,4,limits,3,&out)&&!out.vehicle.fresh&&!out.body.fresh);
 /* A reset or ambiguous time jump cannot revive old data. */
 assert(!n12_first_service(&s,2));
 assert(n12_first_read(&s,2,limits,3,&out)&&!out.vehicle.fresh&&!out.body.fresh);
 n12_first_reset(&s);
 frame(r,0x420,8);r[11]=130;
 assert(n12_first_observe(&s,r,20,0));
 BkPjcanFields pj;
 assert(n12_first_read_pjcan(&s,0,limits,&pj)&&pj.coolant_valid&&pj.coolant_c==90);
 assert(n12_first_service(&s,UINT32_MAX/2u));
 assert(n12_first_service(&s,UINT32_MAX/2u+1u));
 assert(n12_first_service(&s,UINT32_MAX-1u));
 assert(n12_first_service(&s,0));
 assert(n12_first_read(&s,0,limits,3,&out)&&!out.vehicle.fresh);
 n12_first_reset(&s);
 assert(!n12_first_observe(&s,r,19,0));assert(!n12_first_observe(&s,0,20,0));
 limits[0]=UINT32_MAX;assert(!n12_first_read(&s,0,limits,3,&out));
 printf("First update ABI %u: 131072 record cases; %u accepted; state %zu bytes, snapshot %zu bytes (host)\n",n12_first_abi(),accepts,sizeof s,sizeof out);
 return 0;
}
