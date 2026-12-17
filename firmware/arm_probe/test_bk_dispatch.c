#include "bk_raw_signals.h"
#include "n12_stock_state.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 const unsigned ids[]={0x201,0x420,0x265,0x433,0x285,0x400,0x460,0x2a0,0x295};
 const unsigned dlcs[]={8,8,2,8,3,8,8,4,7};
 for(unsigned id=0;id<2048;id++)for(unsigned dlc=0;dlc<16;dlc++)
 for(unsigned flags=0;flags<4;flags++){
  uint8_t r[20]={0},before[20];r[0]=(uint8_t)id;r[1]=(uint8_t)(id>>8);r[10]=(uint8_t)dlc;
  r[8]=(flags&1u)?4:0;r[9]=(flags&2u)?2:0;r[19]=0xab;
  memset(r+11,0x65,8);memcpy(before,r,sizeof r);
  BkState s;bk_reset(&s);
  unsigned expected=0;
  for(unsigned j=0;j<9;j++)if(!flags&&id==ids[j]&&dlc==dlcs[j])expected=1u<<j;
  assert(bk_observe(&s,r,20,UINT32_MAX-2u)==!!expected);
  assert(s.raw.valid==expected&&s.age.seen==expected);
  assert(!memcmp(before,r,sizeof r)); /* never mutate the stock record */
  if(!expected){for(unsigned j=0;j<sizeof s.raw.data;j++)assert(!s.raw.data[j]);}
  uint32_t limits[9]={3,3,3,3,3,3,3,3,3};
  BkSnapshot snap;BkRawSignals raw;
  assert(bk_snapshot(&s,0,limits,&snap)&&bk_raw_signals(&s,0,limits,&raw));
  assert(snap.fresh==expected&&raw.fresh==expected);
  assert(bk_snapshot(&s,1,limits,&snap)&&bk_raw_signals(&s,1,limits,&raw));
  assert(!snap.fresh&&!raw.fresh);
 }
 /* Current model acceptance boundaries, not measured vehicle DLC. */
 const unsigned stock[]={0x086,0x285,0x2a0,0x39e,0x3f3,0x400,0x401,0x433,0x43e,0x445,0x470,0x482,0x48b,0x79d,0x7ff};
 const unsigned min[]={6,1,4,3,7,8,1,7,6,3,7,3,6,2,0};
 for(unsigned id=0;id<2048;id++)for(unsigned dlc=0;dlc<=8;dlc++){
  N12StockState s={0};uint8_t d[8]={0};int expected=0;
  for(unsigned j=0;j<15;j++)if(id==stock[j]&&dlc>=min[j])expected=1;
  assert(!!(n12_stock_observe(&s,(uint16_t)id,d,dlc)&N12_STOCK_ACCEPTED)==expected);
 }
 puts("CAN consolidation: 131072 passive ID/DLC/IDE/RTR and 18432 stock model combinations");
}
