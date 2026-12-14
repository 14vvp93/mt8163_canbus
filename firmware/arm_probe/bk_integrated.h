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
    if(!s)return 0;
    int slot=compact_observe_slot(&s->raw,r,n);
    if(!slot)return 0;
    bk_mark(&s->age,(unsigned)(slot-1),now);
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

/* Shared receipt/freshness mask for all snapshot views. */
static inline int bk_fresh_mask(const BkState *s,uint32_t now,const uint32_t limits[9],uint16_t *out){
    if(!s||!limits||!out)return 0;
    for(unsigned j=0;j<9;j++)if(limits[j]>UINT32_MAX/2u)return 0;
    uint16_t mask=0;
    for(unsigned j=0;j<9;j++)if((s->raw.valid&(1u<<j))&&bk_fresh(&s->age,j,now,limits[j]))mask|=(uint16_t)(1u<<j);
    *out=mask;return 1;
}

/* Snapshot validity is per source, not physical calibration.
 * Slots: 201,420,265,433,285,400,460,2A0,295 in that order.
 * Invalid/stale groups are zeroed, never silently reused. */
typedef struct {
    BkFields fields;
    BkTrip trip;
    BkClimate climate;
    BkAmbient ambient;
    uint8_t door_raw,restraint_raw[8],ac_raw[7];
    uint16_t fresh;
} BkSnapshot;
static inline int bk_snapshot(const BkState *s,uint32_t now,const uint32_t limits[9],BkSnapshot *out){
    uint16_t mask;
    if(!out||!bk_fresh_mask(s,now,limits,&mask))return 0;
    *out=(BkSnapshot){0};
    CompactProbe p=s->raw;
    p.valid=mask;
    out->fresh=p.valid;
    compact_decode(&p,&out->fields);
    if(p.valid&8u){out->door_raw=p.data[18]&0xf0u;out->ambient=bk_ambient(p.data+18);}
    if(p.valid&32u)out->trip=bk_trip(p.data+29);
    if(p.valid&64u)for(unsigned j=0;j<8;j++)out->restraint_raw[j]=p.data[37+j];
    if(p.valid&128u)out->climate=bk_climate(p.data+45);
    if(p.valid&256u)for(unsigned j=0;j<7;j++)out->ac_raw[j]=p.data[49+j];
    return 1;
}
#endif
