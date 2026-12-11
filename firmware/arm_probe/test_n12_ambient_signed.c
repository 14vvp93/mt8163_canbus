#include "n12_ambient_signed.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
int main(void){
 const uint8_t glyph[]={63,24,118,124,89,109,111,56,127,125};
 const unsigned dst[]={1,4,6,5,2,0,3},shift[]={0,2,1};
 for(unsigned a=0;a<256;a++)for(unsigned b=0;b<256;b++){
  int c=(int)((64*(a%4)+b/4+40)%256)-100;
  assert(n12_ambient_candidate_c((uint8_t)a,(uint8_t)b)==c);
  assert(n12_ambient_renderer_arg((uint8_t)a,(uint8_t)b)==(uint8_t)(2*c));
 }
 unsigned count=0;
 for(int c=-100;c<=155;c++)for(unsigned mode=0;mode<3;mode++)for(unsigned fill=0;fill<256;fill++){
  uint8_t seg[14],ind[14],es[14],ei[14];
  memset(seg,fill,14);memset(ind,255-fill,14);
  memcpy(es,seg,14);memcpy(ei,ind,14);
  int valid=c>=-40&&c<=49&&mode<2&&(mode==1||c>=-9);
  if(valid){
   unsigned m=(unsigned)(c<0?-c:c);
   uint8_t g[3];
   if(mode==0){g[0]=c<0?64:glyph[m/10];g[1]=glyph[m%10];g[2]=glyph[0];}
   else{g[0]=c<0?64:0;g[1]=m>=10?glyph[m/10]:0;g[2]=glyph[m%10];}
   for(unsigned digit=0;digit<3;digit++)for(unsigned bit=0;bit<7;bit++){
    unsigned mask=1u<<shift[digit];
    if(g[digit]&(1u<<bit))es[dst[bit]]|=mask;
    else es[dst[bit]]&=(uint8_t)~mask;
   }
   ei[6]&=(uint8_t)~26u;ei[6]|=mode==0?18:2;
   ei[13]&=(uint8_t)~2u;if(mode==0)ei[13]|=2;
  }
  assert(n12_ambient_signed_candidate(seg,ind,c,(N12AmbientLayout)mode,1)==valid);
  assert(!memcmp(seg,es,14)&&!memcmp(ind,ei,14));
  count++;
 }
 uint8_t seg[14]={0},ind[14]={0},zero[14]={0};
 assert(!n12_ambient_signed_candidate(seg,ind,-5,N12_AMB_DECIMAL,0));
 assert(!n12_ambient_signed_candidate(seg,seg,-5,N12_AMB_DECIMAL,1));
 assert(!n12_ambient_signed_candidate(0,ind,-5,N12_AMB_DECIMAL,1));
 assert(!memcmp(seg,zero,14)&&!memcmp(ind,zero,14));
 /* -1.0: only bit0 in segment byte3 belongs to the first digit.
  * -20 uses the alternate proposed integer layout, no guessed sign bit.
  */
 assert(n12_ambient_signed_candidate(seg,ind,-1,N12_AMB_DECIMAL,1));
 for(unsigned j=0;j<7;j++)assert((seg[j]&1)==(j==3));
 assert(n12_ambient_signed_candidate(seg,ind,0,N12_AMB_DECIMAL,1));
 for(unsigned j=0;j<7;j++)assert((seg[j]&1)==(j!=3));
 assert(n12_ambient_signed_candidate(seg,ind,-20,N12_AMB_INTEGER,1));
 /* glyph2 = 0x76, glyph0 = 0x3f, dest shift 2 and 1 respectively.
  * Explicit byte oracle below derived from bit mapping, not renderer.
  */
 const uint8_t expected[]={6,2,6,5,6,2,6};
 for(unsigned j=0;j<7;j++)assert((seg[j]&7)==expected[j]);
 printf("Signed AMB: 65536 decode cases, %u layout cases passed\n",count);
}
