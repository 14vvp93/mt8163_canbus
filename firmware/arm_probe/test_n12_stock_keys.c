#include "n12_stock_keys.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 uint8_t data[8]={0},raw=0xff;
 const uint8_t keys[]={0,48,49,8};
 for(unsigned v=0;v<256;v++){
  data[6]=(uint8_t)v;
  for(unsigned n=0;n<=9;n++){
   raw=0xff;
   int valid=n==7||n==8;
   assert(n12_key470(data,n,&raw)==valid);
   assert(raw==(valid?keys[v/2%4]:255));
  }
 }
 assert(!n12_key470(0,8,&raw));
 assert(!n12_key470(data,8,0));
 /* Exhaustive old/new raw codes, with representative marker and gate bytes.
  * Separate oracle follows the three stock branch destinations.
  */
 const uint8_t markers[]={0,1,2,255},gates[]={0,1,255};
 unsigned long cases=0;
 for(unsigned old=0;old<256;old++)for(unsigned next=0;next<256;next++)
 for(unsigned a=0;a<4;a++)for(unsigned b=0;b<4;b++)
 for(unsigned g=0;g<3;g++)for(unsigned q=0;q<3;q++){
  N12StockKey prev={(uint8_t)old,markers[a]};
  uint8_t ctl=(uint8_t)(old^next),expected=ctl;
  unsigned normalized=markers[b]?next:0;
  N12KeyRoute route;
  if(normalized==old&&markers[b]==markers[a])route=N12_KEY_UNCHANGED;
  else if(gates[g]!=0&&gates[q]==0&&normalized==17){expected|=8;route=N12_KEY_INFO;}
  else if(gates[g]!=0&&gates[q]==0&&normalized==0&&old==17){expected&=(uint8_t)~8u;route=N12_KEY_INFO;}
  else route=N12_KEY_UART;
  assert(n12_stock_key_route(&prev,(uint8_t)next,markers[b],gates[g],gates[q],&ctl)==route);
  assert(prev.raw==normalized&&prev.marker==markers[b]&&ctl==expected);
  cases++;
 }
 /* The same MODE press is routed differently after 433 sets inhibit. */
 N12StockKey p={0};uint8_t ctl=0x80;
 assert(n12_stock_key_route(&p,17,1,1,0,&ctl)==N12_KEY_INFO&&ctl==0x88);
 assert(n12_stock_key_route(&p,17,1,1,0,&ctl)==N12_KEY_UNCHANGED);
 assert(n12_stock_key_route(&p,0,0,1,0,&ctl)==N12_KEY_INFO&&ctl==0x80);
 assert(n12_stock_key_route(&p,17,1,1,1,&ctl)==N12_KEY_UART&&ctl==0x80);
 assert(n12_stock_key_route(&p,0,0,1,1,&ctl)==N12_KEY_UART);
 puts("CAN 470: 2560 cases; stock key route: exhaustive raw/marker/gate combinations passed");
 printf("Stock key route cases: %lu\n",cases);
}
