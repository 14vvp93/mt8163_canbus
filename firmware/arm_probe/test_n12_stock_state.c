#include "n12_stock_state.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 N12StockState s={0};uint8_t d[8]={0};
 for(unsigned x=0;x<256;x++)for(unsigned p=0;p<256;p++){
  d[0]=(uint8_t)x;s.status_ed=(uint8_t)p;
  assert(n12_stock_observe(&s,0x285,d,1)==1);
  assert(s.status_ed==((p&127u)|(x>=64?128u:0u))&&s.seen285);
  d[3]=(uint8_t)x;s.status_ed=(uint8_t)p;
  assert(n12_stock_observe(&s,0x401,d,4)==1);
  assert(s.status_ed==((p&191u)|((x/2)%2?64u:0u))&&s.seen401);
  d[2]=(uint8_t)x;s.status_eb=(uint8_t)p;s.seen433=0;
  assert(n12_stock_observe(&s,0x39e,d,3)==1);
  assert(s.status_eb==((p&251u)|(x>=128?4u:0u)));
  s.seen433=1;s.status_eb=(uint8_t)p;
  assert(n12_stock_observe(&s,0x39e,d,3)==1&&s.status_eb==p);
  d[0]=(uint8_t)x;s.status_eb=(uint8_t)p;s.mode_ec=0;
  assert(n12_stock_observe(&s,0x79d,d,2)==(1u|((x&4u)?8u:16u)));
  assert(s.status_eb==((p&240u)|((x%2)*8u)|(x&6u)|((x/64)%2)));
  s.mode_ec=128;s.status_eb=(uint8_t)p;
  assert(n12_stock_observe(&s,0x79d,d,2)==1&&s.status_eb==p);
 }
 const uint8_t trip[]={0x81,0x34,0xff,0x12,0xe7,0x56,0xfa,0xbc};
 s.uart40[0]=0xf0;
 assert(n12_stock_observe(&s,0x400,trip,8)==1);
 assert(s.trip_unit==1&&s.trip_byte==0x34&&s.trip_e8==0x3f12&&s.trip_d6==0x2756&&s.trip_d8==0x2bc);
 const uint8_t expected[]={0xf1,0x34,0xff,0x12,7,0x56,2,0xbc};
 assert(!memcmp(s.uart40,expected,8));
 const uint8_t ambient[]={0xa0,0,0,2,0,3,0x80,0};
 assert(n12_stock_observe(&s,0x433,ambient,7)==1);
 assert(s.uart40[0]==0xa1&&s.raw433_c2==8&&s.raw433_cd==216&&s.seen433);
 assert(s.status_eb&4);
 memset(d,0,sizeof d);d[4]=0x3f;d[5]=0x80;s.uart40[0]=3;
 assert(n12_stock_observe(&s,0x43e,d,6)==1&&s.stage40==255&&s.uart40[0]==255);
 assert(n12_stock_observe(&s,0x445,d,3)==7);
 assert(n12_stock_observe(&s,0x445,d,3)==1);
 d[6]=2;s.key470=0;
 assert(n12_stock_observe(&s,0x470,d,7)==33&&s.key470==0x30);
 assert(n12_stock_observe(&s,0x470,d,7)==1);
 for(unsigned raw=0;raw<65536;raw++){
  uint8_t v[6]={0,0,0,(uint8_t)(raw>>12),(uint8_t)(raw>>4),(uint8_t)(raw<<4)};
  s.selector086=0;
  assert(n12_stock_observe(&s,0x086,v,6)==1);
  assert(s.raw086==raw&&s.scaled086==(uint16_t)(7744-10*(int)raw));
  s.selector086=1;s.scaled086=0xabcd;
  assert(n12_stock_observe(&s,0x086,v,6)==1);
  unsigned x=raw&32767u;
  assert(s.raw086==(x>8192?x-8192:x));
  assert(s.scaled086==(x>8192?x-8192:0xabcdu));
 }
 const uint8_t climate[]={0x54,0x22,1,0x20};
 s.climate_a[1]=0;s.climate_a[2]=0x70;s.climate_b[0]=0x97;
 assert(n12_stock_observe(&s,0x2a0,climate,4)==1);
 assert(s.climate_a[0]==22&&s.climate_a[1]==0x8d&&s.climate_a[2]==0x73);
 assert(s.climate_b[0]==0xdf&&s.climate_b[1]==1&&s.climate_b[2]==3);
 assert(s.climate_b[3]==14&&s.climate_b[4]==14&&s.climate_raw==44);
 const uint8_t amb[]={2,0x65,0x38,0};
 s.raw433_c2=125;
 assert(n12_stock_observe(&s,0x2a0,amb,4)==1);
 assert(s.climate_a[0]==125&&s.climate_a[2]==0xf0&&s.climate_a[3]==7);
 assert(s.climate_b[1]==1&&s.climate_b[2]==0&&s.climate_b[3]==5&&s.climate_raw==254);
 N12StockState previous;memcpy(&previous,&s,sizeof s);
 const uint16_t ids[]={0x086,0x2a0,0x285,0x39e,0x401,0x433,0x400,0x3f3,0x43e,0x445,0x482,0x48b,0x470,0x79d};
 const unsigned mins[]={6,4,1,3,1,7,8,7,6,3,3,6,7,2};
 for(unsigned i=0;i<sizeof ids/sizeof ids[0];i++){
  for(unsigned n=0;n<mins[i];n++)assert(!n12_stock_observe(&s,ids[i],d,n));
  assert(!n12_stock_observe(&s,ids[i],d,9));
 }
 assert(!n12_stock_observe(&s,0x201,d,8));
 assert(!memcmp(&previous,&s,sizeof s));
 assert(n12_stock_observe(&s,0x7ff,d,0)==1);
 assert(!memcmp(&previous,&s,sizeof s));
 /* Shared UART40 byte: distinguish overwrite from preservation.
  * 433 owns high nibble, 43E owns bits 2..7, 400 owns bit 0.
  * Exercise both source orders, including retained extra bits. */
 for(unsigned a=0;a<256;a++)for(unsigned b=0;b<64;b++)for(unsigned c=0;c<2;c++){
  N12StockState x={0},y={0};
  uint8_t p[8]={(uint8_t)a},q[8]={0,0,0,0,(uint8_t)b,(uint8_t)(c*128)},u[8]={1};
  unsigned extra=((b&1)||c?8u:0u)|((b&2)<<1);
  unsigned high=((b&16)<<3)|((b&32)<<1)|((b&4)<<3)|((b&8)<<1);
  assert(n12_stock_observe(&x,0x433,p,8)==1);
  assert(n12_stock_observe(&x,0x43e,q,6)==1);
  assert(n12_stock_observe(&x,0x400,u,8)==1);
  assert(x.uart40[0]==(high|extra|1u));
  assert(n12_stock_observe(&y,0x43e,q,6)==1);
  assert(n12_stock_observe(&y,0x433,p,8)==1);
  assert(n12_stock_observe(&y,0x400,u,8)==1);
  assert(y.uart40[0]==((a&240u)|extra|1u));
  assert(x.stage40==(high|extra)&&y.stage40==(high|extra));
 }
 /* All DLCs and previous status bytes; short records may have only
  * one allocated byte, so no unconditional B3 access is permitted. */
 for(unsigned n=1;n<=8;n++)for(unsigned x=0;x<256;x++)for(unsigned p=0;p<256;p++){
  N12StockState q={0};uint8_t short_payload[3]={255,255,255};
  uint8_t full[8]={255,255,255,(uint8_t)x};
  q.status_ed=(uint8_t)p;
  assert(n12_stock_observe(&q,0x401,n<4?short_payload:full,n)==1);
  assert(q.seen401&&q.status_ed==((p&191u)|((n>=4&&(x&2u))?64u:0u)));
 }
 puts("Stock state: 393216 status/gate cases, 131072 numeric cases, climate golden records and bounds");
 return 0;
}
