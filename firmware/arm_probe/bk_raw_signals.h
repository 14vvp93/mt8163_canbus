#ifndef BK_RAW_SIGNALS_H
#define BK_RAW_SIGNALS_H
#include "bk_integrated.h"
/* Additional raw fields from existing validated records. No new
 * physical labels, scaling, door identity or fuel-level inference. */
typedef struct {
 uint16_t engine_word2;
 uint8_t body_b3,body_b4,body_b2,body_b7,door_mask;
 uint8_t coolant_byte,distance_candidate_byte,fuel_counter;
 uint16_t fresh;
} BkRawSignals;
static inline int bk_raw_signals(const BkState *s,uint32_t now,const uint32_t limits[9],BkRawSignals *out){
 if(!s||!limits||!out)return 0;
 for(unsigned i=0;i<9;i++)if(limits[i]>UINT32_MAX/2u)return 0;
 *out=(BkRawSignals){0};
 for(unsigned i=0;i<9;i++)if((s->raw.valid&(1u<<i))&&bk_fresh(&s->age,i,now,limits[i]))out->fresh|=(uint16_t)(1u<<i);
 const uint8_t *d=s->raw.data;
 if(out->fresh&1u)out->engine_word2=(uint16_t)((d[2]<<8)|d[3]);
 if(out->fresh&2u){out->coolant_byte=d[8];out->distance_candidate_byte=d[9];out->fuel_counter=d[10];}
 if(out->fresh&8u){out->door_mask=d[18]&240u;out->body_b2=d[20];out->body_b3=d[21];out->body_b4=d[22];out->body_b7=d[25];}
 return 1;
}
#endif
