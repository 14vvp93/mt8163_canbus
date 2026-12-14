#include "n12_local_page.h"
#include "n12_trip_page.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 N12LocalPage p={0};N12TripPage external={0};
 BkState s;bk_reset(&s);
 N12LocalNumber n={0};
 for(unsigned mode=0;mode<5;mode++){
  assert(n12_local_select(&p,mode));
  assert(n12_local_move(&p,1)&&p.mode==(mode+1)%5);
  assert(n12_local_move(&p,-1)&&p.mode==mode);
  assert(!n12_local_move(&p,0)&&p.mode==mode);
 }
 assert(!n12_local_select(&p,5)&&p.mode==4);
 assert(!n12_local_number(&p,&s,0,0,&n));
 uint8_t r[20]={0};r[1]=4;r[10]=8;
 uint32_t tick=UINT32_MAX-20u;
 for(unsigned x=0;x<65536;x++){
  r[11]=(uint8_t)x;r[12]=(uint8_t)x;
  r[13]=r[15]=r[17]=(uint8_t)(x>>8);
  r[14]=r[16]=r[18]=(uint8_t)x;
  assert(bk_observe(&s,r,20,tick));
  for(unsigned mode=1;mode<=4;mode++){
   assert(n12_local_select(&p,mode));
   assert(n12_local_number(&p,&s,tick+50,50,&n));
   unsigned raw=mode<3?(x&16383u):mode==3?(x&2047u):(x&255u);
   assert(n.raw==raw&&n.mode==mode);
   assert(n.special==(raw>=(mode<3?10000u:mode==3?2000u:253u)));
   assert(n.unit==(mode==4?(x&1u):0u));
   assert(!n12_local_number(&p,&s,tick+51,50,&n));
   assert(!n12_page_reset_candidate(&external,tick,50,1));
  }
 }
 assert(n12_local_select(&p,0)&&!n12_local_number(&p,&s,tick,0,&n));
 bk_reset(&s);assert(n12_local_select(&p,1)&&!n12_local_number(&p,&s,tick,0,&n));
 puts("Local page: 262144 raw source and threshold cases, bidirectional cycle and freshness");
}
