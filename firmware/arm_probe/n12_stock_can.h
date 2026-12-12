#ifndef N12_STOCK_CAN_H
#define N12_STOCK_CAN_H
#include <stdint.h>
/* Isolated byte transforms from stock offsets 2730,28F0,2A20,2AA8.
 * Minimum DLC is a safe read bound, not measured vehicle DLC.
 * All input and destination buffers must be distinct.
 */
static inline uint8_t n12_stock_field(unsigned x){return (uint8_t)(x-1u);}
static inline uint8_t n12_stock_mask(uint8_t p,unsigned mask,unsigned v){
 return (uint8_t)((p&~mask)|(v&mask));
}
typedef struct {uint8_t uart33[6],uart32[6];} N12Stock445;
/* Return bit0 for UART33 change, bit1 for UART32 change.
 * Initial previous records are supplied by caller; no automatic send.
 */
static inline unsigned n12_stock_445(N12Stock445 *s,const uint8_t *d,unsigned n){
 if(!s||!d||n<3||n>8)return 0;
 uint8_t a[6]={0,0,n12_stock_field((d[1]>>5)&3u),n12_stock_field((d[0]>>3)&7u),0,n12_stock_field(d[0]&3u)};
 uint8_t b[6]={0,0,n12_stock_field((d[2]>>4)&3u),n12_stock_field((d[1]>>2)&7u),0,n12_stock_field(((d[1]&1u)<<1)|(d[2]>>7))};
 a[4]=a[3];b[4]=b[3];
 unsigned changed=0;
 for(unsigned i=0;i<6;i++){
  if(s->uart33[i]!=a[i])changed|=1u;
  if(s->uart32[i]!=b[i])changed|=2u;
  s->uart33[i]=a[i];s->uart32[i]=b[i];
 }
 return changed;
}
static inline int n12_stock_3f3(uint8_t p[6],const uint8_t *d,unsigned n){
 if(!p||!d||n<7||n>8)return 0;
 p[0]=d[4];p[1]=d[3];p[2]=(uint8_t)(8u+(d[6]>>4));p[3]=(uint8_t)(8u+(d[6]&15u));p[4]=d[2];p[5]=d[0]&1u;
 return 1;
}
static inline int n12_stock_482(uint8_t p[2],const uint8_t *d,unsigned n){
 if(!p||!d||n<3||n>8)return 0;
 unsigned x=(d[1]>>4)&3u,y=((d[1]&3u)<<1)|(d[2]>>7);
 p[0]=n12_stock_mask(p[0],31u,(x==2?8u:x==3?16u:0u)|((d[1]&12u)==8?4u:0u)|(y>=1&&y<=4?y-1u:0u));
 p[1]=n12_stock_mask(p[1],128u,(d[1]&192u)==128?128u:0u);
 return 1;
}
static inline int n12_stock_48b(uint8_t p[9],const uint8_t *d,unsigned n){
 if(!p||!d||n<6||n>8)return 0;
 unsigned x=(d[1]>>4)&7u;
 p[0]=n12_stock_mask(p[0],224u,x==0?160u:x>=2&&x<=5?(x-1u)<<5:0u);
 x=d[1]&14u;
 p[3]=n12_stock_mask(p[3],48u,x==2?16u:x==6?32u:x==8?48u:0u);
 x=((d[1]&1u)<<1)|(d[2]>>7);
 p[3]=n12_stock_mask(p[3],192u,x==1?64u:x==2?128u:0u);
 x=(d[2]>>4)&7u;
 p[4]=n12_stock_mask(p[4],224u,x>=2&&x<=5?(x-1u)<<5:0u);
 p[2]=n12_stock_mask(p[2],128u,(d[2]&12u)==8?128u:0u);
 p[5]=n12_stock_mask(p[5],128u,(d[2]&3u)==2?128u:0u);
 x=d[3]>>5;
 p[4]=n12_stock_mask(p[4],28u,x>=1&&x<=5?(x-1u)<<2:0u);
 x=(d[3]>>3)&3u;
 if(x==1||x==2)p[7]=n12_stock_mask(p[7],1u,x==2?1u:0u);
 x=(d[4]>>4)&7u;
 p[7]=n12_stock_mask(p[7],112u,x>=1&&x<=5?(x-1u)<<4:0u);
 p[7]=n12_stock_mask(p[7],128u,(d[4]&12u)==8?128u:0u);
 x=(d[5]>>3)&7u;
 p[8]=n12_stock_mask(p[8],192u,x>=1&&x<=4?(x-1u)<<6:0u);
 return 1;
}
#endif
