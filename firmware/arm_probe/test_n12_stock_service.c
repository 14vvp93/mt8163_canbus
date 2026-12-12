#include "n12_stock_service.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 N12StockService s;N12StockBatch b;uint8_t wire[64],d[8]={0};
 n12_stock_service_init(&s);
 assert(s.uart_mode==2&&s.state.selector086==0);
 n12_stock_service_event(&s,7,&b);assert(!b.count&&!b.can3f0);
 assert(n12_stock_service_rx(&s,0x445,d,3,&b)==7&&b.count==2);
 assert(b.messages[0].type==0x33&&b.messages[1].type==0x32);
 const uint8_t gold[]={0xfc,9,0x33,0,0,255,255,255,255,0x38};
 assert(n12_stock_service_encode(&s,&b.messages[0],wire,sizeof wire)==sizeof gold);
 assert(!memcmp(wire,gold,sizeof gold));
 assert(n12_stock_service_rx(&s,0x445,d,3,&b)==1&&!b.count);
 d[6]=2;assert(n12_stock_service_rx(&s,0x470,d,7,&b)==33&&b.count==1);
 assert(b.messages[0].type==0x12&&b.messages[0].data[0]==0x30);
 n12_stock_service_init(&s);s.gate2=1;s.gate16=1;
 s.state.uart40[0]=0x80;s.state.fields[9]=0x42;s.record29[1]=7;
 s.refresh_count=5;
 n12_stock_service_event(&s,7,&b);
 assert(b.count==7&&!b.can3f0);
 const uint8_t order[]={0x31,0x40,0x41,0x29,0x40,0x32,0x33};
 for(unsigned i=0;i<7;i++)assert(b.messages[i].type==order[i]);
 assert(b.messages[0].data[5]==0x80&&b.messages[2].data[9]==0x42);
 n12_stock_service_event(&s,3,&b);assert(!b.count);
 s.state.mode_ec=128;s.state.uart40[1]=1;
 n12_stock_service_event(&s,7,&b);assert(!b.count&&!b.can3f0&&s.refresh_count==0);
 s.state.mode_ec=0;n12_stock_service_event(&s,1,&b);assert(b.count==1&&b.messages[0].type==0x40);
 n12_stock_service_init(&s);s.state.seen433=1;
 unsigned count=0,refresh=0;
 for(unsigned i=1;i<=30;i++){
  n12_stock_service_event(&s,4,&b);
  count+=b.can3f0;refresh+=b.count;
  assert(b.can3f0==(i<=20&&i%2==0));
  assert(b.count==(i%6==0));
 }
 assert(count==10&&refresh==5);
 puts("Stock service: ordered batch, change suppression, gates and refresh trace");
 return 0;
}
