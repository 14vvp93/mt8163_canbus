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
 * LSLS #26 tests bit 5, #25 tests bit 6. data[4] bits 4 and 3;
 * INFO shares bit 3 (host bit 6).
 * Apply INFO overlay afterwards only with a qualified gate.
 */
static inline void n12_display_control(uint8_t d[8],uint8_t flags){
 d[0]=(uint8_t)((d[0]&~0x76u)|((flags&1u)<<6)|((flags&2u)<<4)|((flags&4u)<<2)|((flags&8u)>>1)|((flags&16u)>>3));
 d[4]=(uint8_t)((d[4]&~0x18u)|((flags&32u)>>1)|((flags&64u)>>3));
 d[7]=(uint8_t)((d[7]&~0x1cu)|((flags&32u)>>3)|((flags&64u)>>2)|((flags&128u)>>4));
}
/* Stock 2824..283e C2 byte, with explicit signed candidate Celsius.
 * Physical scale and invalid-value range still require captured data.
 */
static inline int16_t n12_ambient_candidate_c(uint8_t b5,uint8_t b6){
 uint8_t c2=(uint8_t)(((b5&3u)<<6)+(b6>>2)+40u);
 return (int16_t)c2-100;
}
/* Stock 149e..14b0: raw renderer argument, not signed Celsius. */
static inline uint8_t n12_ambient_renderer_arg(uint8_t b5,uint8_t b6){
 return (uint8_t)(2*n12_ambient_candidate_c(b5,b6));
}
/* Logical digit selectors recovered at stock file offsets 16b8, 176c,
 * 1c00 and 1c7c. No physical display position is assigned.
 * See docs/research/display/RAISE_DISPLAY_DIGITS.md.
 */
typedef enum {N12_DIGIT_16B8,N12_DIGIT_176C,N12_DIGIT_1C00,N12_DIGIT_1C7C} N12Digit;
static inline uint8_t n12_digit_glyph(uint8_t selector){
 static const uint8_t table[]={0x3f,0x18,0x76,0x7c,0x59,0x6d,0x6f,0x38,0x7f,0x7d};
 return selector<10?table[selector]:selector==10?0x40:0;
}
/* Candidate bit placement only: preserve all unrelated bits of both buffers. */
static inline int n12_display_digit(uint8_t segments[14],uint8_t indicators[14],N12Digit slot,uint8_t selector){
 static const uint8_t positions[4][7]={
  {12,36,52,44,20,4,28},
  {11,35,51,43,19,3,27},
  {16,27,4,3,18,17,19},
  {8,20,1,0,10,9,11}
 };
 if((unsigned)slot>=4||!segments||!indicators)return 0;
 uint8_t *buf=slot<N12_DIGIT_1C00?segments:indicators;
 uint8_t glyph=n12_digit_glyph(selector);
 for(unsigned j=0;j<7;j++){
  unsigned p=positions[slot][j],mask=1u<<(p%8);
  buf[p/8]=(uint8_t)((buf[p/8]&~mask)|((glyph&(1u<<j))?mask:0));
 }
 return 1;
}
/* Stock 1570 ordinary path only. Sentinel and segment placement unresolved.
 * Restrict to positive plausible values until signed handling is recovered.
 */
static inline int n12_temperature_digits(uint8_t raw,uint8_t glyph[3]){
 if(!glyph||raw==0||raw>99)return 0;
 glyph[0]=n12_digit_glyph(raw/20);
 glyph[1]=n12_digit_glyph((raw/2)%10);
 glyph[2]=n12_digit_glyph(raw%2?5:0);
 return 1;
}
/* Stock 1570, byte argument as passed by caller. This is NOT a signed
 * Celsius converter. Raw 00/FE/FF have distinct sentinel paths.
 * Source: docs/research/display/N12_TEMPERATURE_RENDERER.md.
 */
static inline int n12_temperature_render(uint8_t segments[14],uint8_t indicators[14],uint8_t raw){
 static const uint8_t table[]={0x3f,0x18,0x76,0x7c,0x59,0x6d,0x6f,0x38,0x7f,0x7d,0x07,0x4e,0x5b,0x18,0x00,0x04};
 static const uint8_t source[]={5,0,4,6,1,3,2};
 if(!segments||!indicators)return 0;
 unsigned a,b,c;
 int ordinary=raw!=0&&raw<254;
 if(ordinary){a=raw/20;b=(raw/2)%10;c=raw%2?5:0;}
 else{
  a=14;
  b=raw==0?10:raw==255?12:14;
  c=raw==0?11:raw==255?13:14;
 }
 indicators[13]=(uint8_t)((indicators[13]&~2u)|(ordinary?2u:0u));
 indicators[6]=(uint8_t)((indicators[6]&~0x18u)|(ordinary?16u:0u));
 for(unsigned j=0;j<7;j++){
  unsigned k=source[j];
  unsigned bits=((table[a]>>k)&1u)|(((table[b]>>k)&1u)<<2)|(((table[c]>>k)&1u)<<1);
  segments[j]=(uint8_t)((segments[j]&~7u)|bits);
 }
 return 1;
}
#endif
