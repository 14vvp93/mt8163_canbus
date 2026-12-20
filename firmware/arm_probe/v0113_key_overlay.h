#ifndef V0113_KEY_OVERLAY_H
#define V0113_KEY_OVERLAY_H
#include <stdint.h>
#include <stddef.h>
/* Only for the verified 20-byte stock 28F template layout.
 * Caller must own the copy and qualify the actual TX route. */
static inline int n12_info_overlay(uint8_t *copy,size_t n,int qualified,int pulse){
 if(!copy || n!=20 || !qualified || !pulse)return 0;
 if(copy[0]!=0x8f || copy[1]!=2 || copy[2] || copy[3] ||
    copy[4] || copy[5] || copy[6] || copy[7] ||
    copy[8]!=8 || copy[9] || copy[10])return 0;
 if(copy[15]&8u)return 0;
 copy[15]|=8u;
 return 1;
}
#endif
