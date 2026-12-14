#ifndef BK_COMPACT_H
#define BK_COMPACT_H
#ifndef BK_COMPACT_API
#define BK_COMPACT_API static inline
#endif
#include <stdint.h>
#include <stddef.h>

/* Offline prototype. Single-threaded observer, no device I/O. */
typedef struct {
    uint8_t data[56];
    uint16_t valid;
} CompactProbe;

_Static_assert(sizeof(CompactProbe) == 58, "unexpected layout");

BK_COMPACT_API void compact_reset(CompactProbe *p) {
    for (unsigned i = 0; i < sizeof *p; ++i)
        ((uint8_t *)p)[i] = 0;
}

/* Return slot + 1 on acceptance; zero on rejection. */
static inline int compact_observe_slot(CompactProbe *p, const uint8_t *r, size_t n) {
    if (!p || !r || n != 20 || r[8] || r[9] || r[2] || r[3]) return 0;
    unsigned id = r[0] | ((unsigned)r[1] << 8);
    unsigned offset, dlc, bit;
    switch (id) {
        case 0x201: offset=0;  dlc=8; bit=0; break;
        case 0x420: offset=8;  dlc=8; bit=1; break;
        case 0x265: offset=16; dlc=2; bit=2; break;
        case 0x433: offset=18; dlc=8; bit=3; break;
        case 0x285: offset=26; dlc=3; bit=4; break;
        case 0x400: offset=29; dlc=8; bit=5; break;
        case 0x460: offset=37; dlc=8; bit=6; break;
        case 0x2A0: offset=45; dlc=4; bit=7; break;
        case 0x295: offset=49; dlc=7; bit=8; break;
        default: return 0;
    }
    if (r[10] != dlc) return 0;
    for (unsigned i=0; i<dlc; ++i) p->data[offset+i]=r[11+i];
    p->valid |= (uint16_t)(1u << bit);
    return (int)bit+1;
}
BK_COMPACT_API int compact_observe(CompactProbe *p,const uint8_t *r,size_t n){
    return compact_observe_slot(p,r,n)!=0;
}

/* Candidate BK source mappings; validity is receipt, not freshness. */
typedef struct {
    uint16_t rpm_raw, speed_centi_kmh;
    uint8_t pedal_raw, fuel_counter;
    int16_t coolant_candidate_c;
    uint8_t left, right, ignition, handbrake, reverse, high_beam_candidate;
    uint16_t valid;
} BkFields;

BK_COMPACT_API void compact_decode(const CompactProbe *p, BkFields *v) {
    *v = (BkFields){0};
    v->valid=p->valid;
    if(p->valid & 1) {
        v->rpm_raw=(uint16_t)((p->data[0]<<8)|p->data[1]);
        v->speed_centi_kmh=(uint16_t)((p->data[4]<<8)|p->data[5]);
        v->pedal_raw=p->data[6];
    }
    if(p->valid & 2) {
        v->coolant_candidate_c=(int16_t)p->data[8]-40;
        v->fuel_counter=p->data[10];
    }
    if(p->valid & 4) {
        v->left=!!(p->data[16]&0x20);
        v->right=!!(p->data[16]&0x40);
    }
    if(p->valid & 8) {
        v->handbrake=!!(p->data[21]&1);
        v->reverse=!!(p->data[21]&2);
        v->high_beam_candidate=!!(p->data[21]&0x40);
    }
    if(p->valid & 16) v->ignition=!!(p->data[26]&0x20);
}

#endif
