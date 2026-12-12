#include "n12_stock_can.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 uint8_t d[8]={0},p[9],old[9];
 N12Stock445 s={{0},{0}};
 assert(n12_stock_445(&s,d,3)==3);
 const uint8_t empty[]={0,0,255,255,255,255};
 assert(!memcmp(s.uart33,empty,6)&&!memcmp(s.uart32,empty,6));
 assert(!n12_stock_445(&s,d,8));
 d[0]=0x1a;d[1]=0x65;d[2]=0xb0;
 assert(n12_stock_445(&s,d,3)==3);
 const uint8_t a[]={0,0,2,2,2,1},b[]={0,0,2,0,0,2};
 assert(!memcmp(s.uart33,a,6)&&!memcmp(s.uart32,b,6));
 d[0]^=1;assert(n12_stock_445(&s,d,3)==1);
 d[2]^=0x10;assert(n12_stock_445(&s,d,3)==2);
 N12Stock445 prev=s;
 for(unsigned n=0;n<3;n++)assert(!n12_stock_445(&s,d,n));
 assert(!memcmp(&prev,&s,sizeof s));
 d[0]=1;d[2]=0x34;d[3]=0x56;d[4]=0x78;d[6]=0xaf;
 assert(n12_stock_3f3(p,d,7));
 const uint8_t c[]={0x78,0x56,18,23,0x34,1};
 assert(!memcmp(p,c,6));
 static const uint8_t upper[]={0,0,8,16},low[]={0,0,1,2,3,0,0,0};
 for(unsigned v=0;v<256;v++)for(unsigned w=0;w<256;w++){
  d[1]=(uint8_t)v;d[2]=(uint8_t)w;p[0]=0xff;p[1]=0x55;
  assert(n12_stock_482(p,d,3));
  assert(p[0]==(224u|upper[(v/16)%4]|((v/4)%4==2?4u:0u)|low[(v%4)*2+w/128]));
  assert(p[1]==(0x55u|(v/64==2?128u:0u)));
 }
 static const uint8_t first[]={160,0,32,64,96,128,0,0};
 static const uint8_t high[]={0,0,32,64,96,128,0,0};
 static const uint8_t mid[]={0,0,4,8,12,16,0,0};
 static const uint8_t shift[]={0,0,16,32,48,64,0,0};
 static const uint8_t last[]={0,0,64,128,192,0,0,0};
 for(unsigned pos=1;pos<=5;pos++)for(unsigned v=0;v<256;v++)for(unsigned seed=0;seed<256;seed++){
  memset(d,0,sizeof d);d[pos]=(uint8_t)v;memset(p,(int)seed,sizeof p);
  assert(n12_stock_48b(p,d,6));
  unsigned u=d[1],t=d[2],j=d[3],k=d[4],l=d[5],cross=(u%2)*2+t/128;
  unsigned x=(u/2)%8,y=(j/8)%4;
  assert(p[0]==((seed&31u)|first[(u/16)%8]));
  assert(p[1]==seed&&p[6]==seed);
  assert(p[2]==((seed&127u)|((t/4)%4==2?128u:0u)));
  assert(p[3]==((seed&15u)|(x==1?16u:x==3?32u:x==4?48u:0u)|(cross==1?64u:cross==2?128u:0u)));
  assert(p[4]==((seed&3u)|high[(t/16)%8]|mid[j/32]));
  assert(p[5]==((seed&127u)|(t%4==2?128u:0u)));
  assert(p[7]==((seed&14u)|(y==1?0u:y==2?1u:seed&1u)|shift[(k/16)%8]|((k/4)%4==2?128u:0u)));
  assert(p[8]==((seed&63u)|last[(l/8)%8]));
 }
 memset(p,0xa5,sizeof p);memcpy(old,p,sizeof p);
 assert(!n12_stock_48b(p,d,5)&&!n12_stock_48b(p,d,9));
 assert(!n12_stock_482(p,d,2)&&!n12_stock_3f3(p,d,6));
 assert(!n12_stock_48b(p,0,8)&&!n12_stock_482(0,d,8));
 assert(!memcmp(p,old,sizeof p));
 puts("Stock CAN: 393216 field cases plus golden records and bounds");
 return 0;
}
