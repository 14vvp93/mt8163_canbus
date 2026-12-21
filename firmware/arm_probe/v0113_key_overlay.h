#ifndef V0113_KEY_OVERLAY_H
#define V0113_KEY_OVERLAY_H
#include <stdint.h>
#include <stddef.h>
/* Only for the verified 20-byte stock 28F template layout.
 * Caller must own the copy and qualify the actual TX route. */
static inline int n12_info_record(const uint8_t *copy,size_t n){
 if(!copy || n!=20)return 0;
 if(copy[0]!=0x8f || copy[1]!=2 || copy[2] || copy[3] ||
    copy[4] || copy[5] || copy[6] || copy[7] ||
    copy[8]!=8 || copy[9] || copy[10])return 0;
 return 1;
}
static inline int n12_info_base_low(const uint8_t *copy,size_t n){
 return n12_info_record(copy,n) && !(copy[15]&8u);
}
static inline int n12_info_overlay(uint8_t *copy,size_t n,int qualified,int pulse){
 if(!qualified || !pulse || !n12_info_base_low(copy,n))return 0;
 copy[15]|=8u;
 return 1;
}
#endif
