#ifndef N12_TRIP_PAGE_H
#define N12_TRIP_PAGE_H
#include "bk_fields.h"
/* Explicit external observation only. A trip value is never page evidence.
 * Offline qualification contract; no gesture dispatch or I/O. */
enum {N12_PAGE_UNKNOWN,N12_PAGE_CLOCK,N12_PAGE_CURRENT,N12_PAGE_AVERAGE,N12_PAGE_RANGE,N12_PAGE_SPEED};
typedef struct {uint32_t tick;uint8_t page;} N12TripPage;
static inline void n12_page_clear(N12TripPage *p){*p=(N12TripPage){0};}
static inline int n12_page_observe(N12TripPage *p,unsigned page,uint32_t tick){
 if(!p)return 0;
 if(page<N12_PAGE_CLOCK||page>N12_PAGE_SPEED||
    (p->page&&(uint32_t)(tick-p->tick)>UINT32_MAX/2u)){
  n12_page_clear(p);return 0;
 }
 p->page=(uint8_t)page;p->tick=tick;return 1;
}
static inline int n12_page_reset_candidate(const N12TripPage *p,uint32_t now,uint32_t limit,int gate){
 return p&&gate&&limit<=UINT32_MAX/2u&&(uint32_t)(now-p->tick)<=limit&&
  (p->page==N12_PAGE_AVERAGE||p->page==N12_PAGE_SPEED);
}
#endif
