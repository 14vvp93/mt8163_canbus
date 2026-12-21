#ifndef N12_FIRST_UPDATE_H
#define N12_FIRST_UPDATE_H
#include "bk_raw_signals.h"
#include "bk_body_sources.h"
#include "bk_pjcan_fields.h"

/* First stock-preserving update candidate. Caller-supplied memory and time,
 * single foreground owner; no hardware operations or fixed addresses.
 * Ingress timestamp is monotonic consumer time, not a queued IRQ timestamp.
 * Caller must signal discontinuity/loss and service within half a tick range. */
#define N12_FIRST_ABI 1u
typedef struct {
 BkState vehicle;
 BkBodySources body;
 uint32_t clock;
 uint8_t clock_valid;
} N12FirstUpdate;
typedef struct {
 BkSnapshot vehicle;
 BkRawSignals raw;
 BkBodyEvidence body;
} N12FirstSnapshot;

void n12_first_reset(N12FirstUpdate *s);
int n12_first_service(N12FirstUpdate *s,uint32_t now);
int n12_first_observe(N12FirstUpdate *s,const uint8_t *record,size_t size,uint32_t now);
int n12_first_read(N12FirstUpdate *s,uint32_t now,const uint32_t limits[9],
                  uint32_t limit43e,N12FirstSnapshot *out);
/* Source-qualified passive view; same clock/freshness semantics as first_read. */
static inline int n12_first_read_pjcan(N12FirstUpdate *s,uint32_t now,const uint32_t limits[9],BkPjcanFields *out){
 if(!s||!limits||!out)return 0;
 for(unsigned i=0;i<9;i++)if(limits[i]>UINT32_MAX/2u)return 0;
 if(!n12_first_service(s,now)){*out=(BkPjcanFields){0};return 0;}
 return bk_read_pjcan(&s->vehicle,now,limits,out);
}
unsigned n12_first_abi(void);
#endif
