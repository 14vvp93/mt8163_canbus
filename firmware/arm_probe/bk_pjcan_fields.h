#ifndef BK_PJCAN_FIELDS_H
#define BK_PJCAN_FIELDS_H
#include "bk_integrated.h"
/* Read-only interpretation of already reported BK records. No added stored
 * state, wire slots or hardware activity. Source mapping, not car calibration.
 * 'fresh' has the existing slot bit indices; coolant_valid excludes 0xFF. */
typedef struct {
 uint16_t fresh;
 int16_t coolant_c;
 uint8_t coolant_valid,indicator_state,acc_nonzero;
 uint8_t body_flags,body_sensor_bits,temp1_raw,temp2_raw,temp1_control,temp2_control;
 uint8_t restraint_bits;
} BkPjcanFields;
static inline int bk_read_pjcan(const BkState *s,uint32_t now,const uint32_t limits[9],BkPjcanFields *out){
 uint16_t mask;
 if(!out||!bk_fresh_mask(s,now,limits,&mask))return 0;
 *out=(BkPjcanFields){0};
 out->fresh=mask&0x5eu;
 const uint8_t *d=s->raw.data;
 if((mask&2u)&&d[8]!=255u){
  int16_t c=(int16_t)d[8]-40;
  out->coolant_c=c>127?c-256:c;
  out->coolant_valid=1;
 }
 if(mask&4u)out->indicator_state=(d[16]>>5)&3u;
 if(mask&8u){
  out->body_flags=(d[18]>>3)&31u; /* bit4..0 = frame B0 bit7..3 */
  out->body_sensor_bits=d[21]&3u;
  out->temp1_raw=d[20];out->temp2_raw=d[24];
  out->temp1_control=d[19]&1u;out->temp2_control=d[23]&1u;
 }
 if(mask&16u)out->acc_nonzero=d[26]!=0;
 if(mask&64u)out->restraint_bits=(d[38]>>5)&3u;
 return 1;
}
#endif
