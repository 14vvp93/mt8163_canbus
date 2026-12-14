#include "bk_body_sources.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 for(unsigned a=0;a<16;a++)for(unsigned b=0;b<256;b++)for(unsigned c=0;c<2;c++){
  BkBodySources s={0};BkBodyEvidence e;
  uint32_t t=UINT32_MAX-5u;
  uint8_t d[8]={0};d[0]=(uint8_t)(a<<4);d[4]=(uint8_t)b;d[5]=(uint8_t)(c<<7);
  assert(bk_body_observe(&s,0x433,d,8,t));
  assert(bk_body_observe(&s,0x43e,d,6,t+2));
  unsigned m=((b&16u)<<3)|((b&32u)<<1)|((b&4u)<<3)|((b&8u)<<1);
  assert(bk_body_evidence(&s,t+10,10,10,&e)&&e.fresh==3);
  assert(e.mask433==(a<<4)&&e.mask43e==m&&e.disagreement==((a<<4)^m));
  assert(e.extra43e==(((b&1u)||c?8u:0u)|((b&2u)<<1)));
  assert(bk_body_evidence(&s,t+11,10,10,&e)&&e.fresh==2&&!e.disagreement&&!e.mask433);
  assert(bk_body_evidence(&s,t+13,10,10,&e)&&!e.fresh&&!e.extra43e&&!e.mask43e);
  assert(!bk_body_observe(&s,0x43e,d,5,t+14));
  assert(!bk_body_observe(&s,0x433,d,8,t-1));
 }
 puts("BK body evidence: 8192 source combinations, disagreement and independent expiry");
}
