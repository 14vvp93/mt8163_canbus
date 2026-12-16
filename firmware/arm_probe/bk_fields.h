#ifndef BK_FIELDS_H
#define BK_FIELDS_H
#include <stdint.h>
typedef struct { uint32_t last[9]; uint16_t seen; } BkAge;
static inline void bk_mark(BkAge *a,unsigned slot,uint32_t now) {
    if(slot<9){a->last[slot]=now;a->seen|=(uint16_t)(1u<<slot);}
}
static inline int bk_fresh(const BkAge *a,unsigned slot,uint32_t now,uint32_t limit) {
    return slot<9 && limit<=UINT32_MAX/2u && (a->seen&(1u<<slot)) && (uint32_t)(now-a->last[slot])<=limit;
}
/* Service at least once per half-range. Once a receipt exceeds every
 * supported read limit, forget its freshness before full timer wrap. */
static inline void bk_age_expire(BkAge *a,uint32_t now){
    for(unsigned i=0;i<9;i++)
        if((a->seen&(1u<<i))&&(uint32_t)(now-a->last[i])>UINT32_MAX/2u)
            a->seen&=(uint16_t)~(1u<<i);
}
/* Caller must establish continuity; no calibrated fuel units. */
static inline uint8_t bk_fuel_delta(uint8_t previous,uint8_t current) {
    return (uint8_t)(current-previous);
}
typedef struct {uint16_t current,average,range;uint8_t speed,unit,available;} BkTrip;
static inline BkTrip bk_trip(const uint8_t *d) {
    BkTrip t={0};
    t.unit=d[0]&1;t.speed=d[1];
    t.current=((d[2]&63u)<<8)|d[3];
    t.average=((d[4]&63u)<<8)|d[5];
    t.range=((d[6]&7u)<<8)|d[7];
    /* Only observed FFFE sentinel is screened, other codes unresolved. */
    for(unsigned i=0;i<3;i++) if(d[2+2*i]!=255||d[3+2*i]!=254)t.available|=1u<<i;
    return t;
}
typedef struct {uint8_t flags,fan,airflow_code,setpoint_bcd,setpoint_valid,ambient_selected;} BkClimate;
static inline BkClimate bk_climate(const uint8_t *d) {
    BkClimate c={0};
    c.flags=d[0];unsigned n=(d[3]>>3)&15;
    c.fan=n?n-1:0;c.airflow_code=((d[2]&5)<<4)|((d[3]>>4)&8);
    c.setpoint_bcd=10*(d[1]>>4)+(d[1]&15);
    c.ambient_selected=!!(d[0]&2);
    c.setpoint_valid=n&&!c.ambient_selected&&(d[1]>>4)<=9&&(d[1]&15)<=9;
    return c;
}
/* Raw ambient arithmetic from 433, physical scale not calibrated.
 * Do not use the wrapped SPI renderer argument as a signed temperature. */
typedef struct {uint8_t c2,cd,renderer;int16_t candidate_c;} BkAmbient;
static inline BkAmbient bk_ambient(const uint8_t *d){
    unsigned x=(d[5]&3u)*64u,y=d[6]>>2;
    BkAmbient a;
    a.c2=(uint8_t)(x+y+40u);
    a.cd=(uint8_t)(x+2u*y-40u);
    a.renderer=(uint8_t)(2u*a.c2-200u);
    a.candidate_c=(int16_t)a.c2-100;
    return a;
}
/* Exact half-step field, independent of physical unit interpretation. */
static inline unsigned bk_setpoint_half_raw(const uint8_t *d){
    return 2u*(10u*(d[1]>>4)+(d[1]&15u))+((d[2]&0x38u)!=0);
}
#endif
