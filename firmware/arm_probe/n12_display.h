#ifndef N12_DISPLAY_H
#define N12_DISPLAY_H
#include <stdint.h>
/* Proposed ASCII normalization, not exact stock short-text behavior. */
static inline int n12_display_text(uint8_t a[8],uint8_t b[8],uint8_t spi[14],const uint8_t *text,unsigned n){
 if(n>12||(!text&&n))return 0;
 for(unsigned i=0;i<n;i++)if(text[i]<32||text[i]>126)return 0;
 for(unsigned i=0;i<14;i++){
  uint8_t c=i<n?text[i]:32;
  if(i<7)a[i+1]=c;else b[i-6]=c;
  if(i<12)spi[i]=c;
 }
 return 1;
}
/* Raw status mapping from recovered stock handler. */
static inline uint8_t n12_status43e(uint8_t previous,uint8_t b,uint8_t c){
 return (uint8_t)((previous&3u)|((b&16u)<<3)|((b&32u)<<1)|((b&4u)<<3)|((b&8u)<<1)|(((b&1u)||(c&128u))?8u:0u)|((b&2u)<<1));
}
/* Stock handlers at file offsets 2e60 and 2ff4.
 * Input is the host control byte, NOT raw 2A0 climate data.
 * Host bit 5 and bit 6 update data[4] bits 3 and 4; INFO shares bit 3.
 * Apply INFO overlay afterwards only with a qualified gate.
 */
static inline void n12_display_control(uint8_t d[8],uint8_t flags){
 d[0]=(uint8_t)((d[0]&~0x76u)|((flags&1u)<<6)|((flags&2u)<<4)|((flags&4u)<<2)|((flags&8u)>>1)|((flags&16u)>>3));
 d[4]=(uint8_t)((d[4]&~0x18u)|((flags&32u)>>2)|((flags&64u)>>2));
 d[7]=(uint8_t)((d[7]&~0x1cu)|((flags&32u)>>1)|((flags&64u)>>4)|((flags&128u)>>4));
}
/* Stock 149e..14b0: raw renderer argument, not signed Celsius. */
static inline uint8_t n12_ambient_renderer_arg(uint8_t b5,uint8_t b6){
 uint8_t c2=(uint8_t)(((b5&3u)<<6)+(b6>>2)+40u);
 return (uint8_t)(2*(int)c2-200);
}
/* Stock 1570 ordinary path only. Sentinel and segment placement unresolved.
 * Restrict to positive plausible values until signed handling is recovered.
 */
static inline int n12_temperature_digits(uint8_t raw,uint8_t glyph[3]){
 static const uint8_t table[]={0x3f,0x18,0x76,0x7c,0x59,0x6d,0x6f,0x38,0x7f,0x7d};
 if(!glyph||raw==0||raw>99)return 0;
 glyph[0]=table[raw/20];
 glyph[1]=table[(raw/2)%10];
 glyph[2]=table[(5*(raw%2))%10];
 return 1;
}
#endif
