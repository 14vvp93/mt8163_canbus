#ifndef N12_AMBIENT_SIGNED_H
#define N12_AMBIENT_SIGNED_H
#include "n12_display.h"
/* Separate, opt-in research renderer. No automatic overlay or transmission.
 * Decimal layout: -9..49 C as signed tens/units/.0, including numeric zero.
 * Integer layout: -40..-10 C as minus/tens/units; requires independent
 * confirmation that the third slot supports a full digit and the two
 * cleared annunciator bits suppress the decimal presentation.
 * The supported range is a proposed test policy, not vehicle calibration.
 */
typedef enum {N12_AMB_DECIMAL,N12_AMB_INTEGER} N12AmbientLayout;
static inline int n12_ambient_signed_candidate(uint8_t seg[14],uint8_t ind[14],int c,N12AmbientLayout layout,int qualified){
 if(!qualified||!seg||!ind||seg==ind||c<-40||c>49)return 0;
 if(layout!=N12_AMB_DECIMAL&&layout!=N12_AMB_INTEGER)return 0;
 if(layout==N12_AMB_DECIMAL&&c<-9)return 0;
 unsigned mag=(unsigned)(c<0?-c:c);
 uint8_t a,b,f;
 if(layout==N12_AMB_DECIMAL){
  a=c<0?0x40:n12_digit_glyph((uint8_t)(mag/10));
  b=n12_digit_glyph((uint8_t)(mag%10));
  f=n12_digit_glyph(0);
 }else{
  a=c<0?0x40:0;
  b=mag>=10?n12_digit_glyph((uint8_t)(mag/10)):0;
  f=n12_digit_glyph((uint8_t)(mag%10));
 }
 /* Digit mapping independently recovered at 1570. Middle segment
  * source bit6 -> segment byte3 bits0/2/1 for slots A/B/C.
  */
 static const uint8_t src[]={5,0,4,6,1,3,2};
 for(unsigned j=0;j<7;j++){
  unsigned k=src[j];
  seg[j]=(uint8_t)((seg[j]&~7u)|((a>>k)&1u)|(((b>>k)&1u)<<2)|(((f>>k)&1u)<<1));
 }
 /* Stock ordinary vs sentinel annunciator patterns, NOT a verified
  * decimal-point mask. Integer layout is deliberately experimental.
  */
 ind[6]=(uint8_t)((ind[6]&~0x1au)|2u|(layout==N12_AMB_DECIMAL?16u:0u));
 ind[13]=(uint8_t)((ind[13]&~2u)|(layout==N12_AMB_DECIMAL?2u:0u));
 return 1;
}
#endif
