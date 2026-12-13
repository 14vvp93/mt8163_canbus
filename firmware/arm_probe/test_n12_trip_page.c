#include "n12_trip_page.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 for(unsigned page=0;page<256;page++)for(unsigned gate=0;gate<2;gate++){
  N12TripPage p={0};uint32_t t=UINT32_MAX-20u;
  int valid=page>=1&&page<=5;
  assert(n12_page_observe(&p,page,t)==valid);
  for(unsigned age=0;age<=100;age++){
   int expect=gate&&age<=50&&(page==N12_PAGE_AVERAGE||page==N12_PAGE_SPEED);
   assert(n12_page_reset_candidate(&p,t+age,50,gate)==expect);
  }
  assert(!n12_page_reset_candidate(&p,t,UINT32_MAX,1));
  n12_page_clear(&p);assert(!n12_page_reset_candidate(&p,t,50,1));
 }
 N12TripPage p={0};
 assert(n12_page_observe(&p,N12_PAGE_AVERAGE,100));
 assert(!n12_page_observe(&p,N12_PAGE_SPEED,99)&&!p.page);
 puts("Trip page: 51712 freshness/gate/page cases, wrap and invalidation passed");
}
