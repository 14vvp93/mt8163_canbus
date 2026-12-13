#ifndef BK_INTEGRATED_H
#define BK_INTEGRATED_H
#ifndef BK_INTEGRATED_API
#define BK_INTEGRATED_API static inline
#endif
#include "bk_compact.h"
#include "bk_fields.h"
typedef struct { CompactProbe raw; BkAge age; } BkState;
BK_INTEGRATED_API void bk_reset(BkState *s) {
    compact_reset(&s->raw);
    s->age=(BkAge){0};
}
BK_INTEGRATED_API int bk_observe(BkState *s,const uint8_t *r,size_t n,uint32_t now) {
    if(!compact_observe(&s->raw,r,n))return 0;
    unsigned slot;
    switch(r[0]|((unsigned)r[1]<<8)){
        case 0x201:slot=0;break;case 0x420:slot=1;break;
        case 0x265:slot=2;break;case 0x433:slot=3;break;
        case 0x285:slot=4;break;case 0x400:slot=5;break;
        case 0x460:slot=6;break;case 0x2A0:slot=7;break;
        default:slot=8;break;
    }
    bk_mark(&s->age,slot,now);
    return 1;
}
BK_INTEGRATED_API int bk_read_trip(const BkState *s,uint32_t now,uint32_t limit,BkTrip *out){
    if(!bk_fresh(&s->age,5,now,limit))return 0;
    *out=bk_trip(s->raw.data+29);return 1;
}
BK_INTEGRATED_API int bk_read_climate(const BkState *s,uint32_t now,uint32_t limit,BkClimate *out){
    if(!bk_fresh(&s->age,7,now,limit))return 0;
    *out=bk_climate(s->raw.data+45);return 1;
}

/* 201 candidate only, separate from 400 trip average speed.
 * No output mutation on missing/stale input. Caller qualifies MS-CAN and
 * resets observer on capture loss; physical RPM scale remains unverified. */
BK_INTEGRATED_API int bk_read_motion(const BkState *s,uint32_t now,uint32_t limit,BkFields *out){
    if(!s||!out||limit>UINT32_MAX/2u||!bk_fresh(&s->age,0,now,limit))return 0;
    CompactProbe motion=s->raw;
    motion.valid=1;
    compact_decode(&motion,out);
    return 1;
}

/* Ambient availability is independent of the climate AMB selection.
 * No stale substitution; no change to LCD rendering policy. */
BK_INTEGRATED_API int bk_read_ambient(const BkState *s,uint32_t now,uint32_t limit,BkAmbient *out){
    if(!s||!out||limit>UINT32_MAX/2u||!bk_fresh(&s->age,3,now,limit))return 0;
    *out=bk_ambient(s->raw.data+18);return 1;
}

#endif
