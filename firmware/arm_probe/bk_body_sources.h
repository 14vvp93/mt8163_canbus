#ifndef BK_BODY_SOURCES_H
#define BK_BODY_SOURCES_H
#include <stdint.h>
#include "n12_display.h"
/* Independent passive evidence; never replace stock last-writer state.
 * No door identity or trunk assignment. Full 433 and >=6-byte 43E only. */
typedef struct {uint32_t tick433,tick43e;uint8_t mask433,mask43e,seen;} BkBodySources;
typedef struct {uint8_t mask433,mask43e,disagreement,extra43e,fresh;} BkBodyEvidence;
static inline int bk_body_observe(BkBodySources *s,unsigned id,const uint8_t *d,unsigned n,uint32_t tick){
 if(!s||!d)return 0;
 if(id==0x433&&n==8){
  if((s->seen&1u)&&(uint32_t)(tick-s->tick433)>UINT32_MAX/2u)return 0;
  s->mask433=d[0]&240u;s->tick433=tick;s->seen|=1u;return 1;
 }
 if(id==0x43e&&n>=6&&n<=8){
  if((s->seen&2u)&&(uint32_t)(tick-s->tick43e)>UINT32_MAX/2u)return 0;
  s->mask43e=n12_status43e(0,d[4],d[5]);s->tick43e=tick;s->seen|=2u;return 1;
 }
 return 0;
}
/* Same half-range maintenance contract as BkAge. Expired receipts cannot
 * become fresh after a complete timer wrap. */
static inline void bk_body_expire(BkBodySources *s,uint32_t now){
 if((s->seen&1u)&&(uint32_t)(now-s->tick433)>UINT32_MAX/2u)s->seen&=(uint8_t)~1u;
 if((s->seen&2u)&&(uint32_t)(now-s->tick43e)>UINT32_MAX/2u)s->seen&=(uint8_t)~2u;
}
static inline int bk_body_evidence(const BkBodySources *s,uint32_t now,uint32_t limit433,uint32_t limit43e,BkBodyEvidence *out){
 if(!s||!out||limit433>UINT32_MAX/2u||limit43e>UINT32_MAX/2u)return 0;
 *out=(BkBodyEvidence){0};
 if((s->seen&1u)&&(uint32_t)(now-s->tick433)<=limit433){out->fresh|=1u;out->mask433=s->mask433;}
 if((s->seen&2u)&&(uint32_t)(now-s->tick43e)<=limit43e){out->fresh|=2u;out->mask43e=s->mask43e&240u;out->extra43e=s->mask43e&12u;}
 if(out->fresh==3u)out->disagreement=out->mask433^out->mask43e;
 return 1;
}
#endif
