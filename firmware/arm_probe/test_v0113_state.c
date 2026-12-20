#include "v0113_state.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {unsigned calls;int allow;uint8_t data[BK_WIRE_SIZE];} Capture;
static int capture(void *user,const uint8_t *data,size_t n){
 Capture *s=user;
 assert(n==sizeof s->data);
 ++s->calls;memcpy(s->data,data,n);
 return s->allow;
}
int main(void){
 const uint8_t cmd=0xde; /* test-only, never allocated */
 uint32_t limits[9]={50,50,50,50,50,50,50,50,50};
 uint32_t now;
 Capture out={0};
 uint8_t r[20]={1,2},copy[20];
 r[10]=8;r[11]=1;r[12]=2;
 memcpy(copy,r,sizeof r);
 assert(!n12_v0113_context(&now));
 n12_v0113_ticks=100;
 n12_v0113_start();
 n12_v0113_observe_record(r);
 assert(!memcmp(r,copy,sizeof r));
 assert(!n12_v0113_report(limits,0,0,cmd,capture,&out));
 assert(!n12_v0113_report(limits,1,1,cmd,capture,&out));
 assert(out.calls==0);
 assert(!n12_v0113_report(limits,0,1,cmd,capture,&out));
 assert(out.calls==1&&out.data[6]==0x80&&out.data[7]==0);
 out.allow=1;
 assert(n12_v0113_report(limits,0,1,cmd,capture,&out));
 assert(out.calls==2&&out.data[0]==0xfc&&out.data[2]==cmd&&
        out.data[6]==0x80&&out.data[7]==0&&out.data[8]==1&&out.data[9]==2);
 n12_v0113_ticks=199;
 assert(!n12_v0113_report(limits,0,1,cmd,capture,&out));
 n12_v0113_ticks=200;
 assert(!n12_v0113_report(limits,1,1,cmd,capture,&out));
 assert(n12_v0113_report(limits,0,1,cmd,capture,&out));
 assert(out.data[6]==0&&out.data[7]==1);
 for(unsigned i=8;i<16;i++)assert(out.data[i]==0);
 n12_v0113_ticks=500;
 n12_v0113_observe_record(r);
 assert(n12_v0113_report(limits,0,1,cmd,capture,&out));
 assert(out.data[6]==0x80&&out.data[7]==2);
 n12_v0113_stop();
 assert(!n12_v0113_report(limits,0,1,cmd,capture,&out));
 assert(!n12_v0113_service());
 n12_v0113_ticks=UINT32_MAX-4u;
 n12_v0113_start();
 n12_v0113_observe_record(r);
 n12_v0113_ticks=1;
 assert(n12_v0113_report(limits,0,1,cmd,capture,&out));
 assert(out.data[6]==0x80&&out.data[7]==0);
 n12_v0113_ticks=0;
 assert(!n12_v0113_service()&&!n12_v0113_context(&now));
 n12_v0113_start();
 n12_v0113_ticks=1;
 assert(!n12_v0113_report(limits,0,1,cmd,capture,&out));
 n12_v0113_stop();
 /* Stock descriptor snapshot: wrapped busy queue, malformed layout,
  * loss and explicit reactivation; no access to physical addresses. */
 N12V0113TxView view={0x20001008u,255,0,256};
 n12_v0113_ticks=1000;
 n12_v0113_start();
 n12_v0113_observe_record(r);
 unsigned calls=out.calls;
 assert(!n12_v0113_foreground(1,&view,limits,1,cmd,capture,&out));
 assert(out.calls==calls);
 view.read=0;
 assert(n12_v0113_foreground(1,&view,limits,1,cmd,capture,&out));
 assert(out.calls==calls+1);
 view.write=256;
 assert(!n12_v0113_foreground(1,&view,limits,1,cmd,capture,&out));
 assert(!n12_v0113_context(&now));
 view.write=0;
 assert(!n12_v0113_foreground(1,&view,limits,1,cmd,capture,&out));
 n12_v0113_start();
 n12_v0113_observe_record(r);
 assert(!n12_v0113_foreground(0,&view,limits,1,cmd,capture,&out));
 assert(!n12_v0113_context(&now));
 n12_v0113_start();
 view.backing++;
 assert(!n12_v0113_foreground(1,&view,limits,1,cmd,capture,&out));
 assert(!n12_v0113_context(&now));
 n12_v0113_start();
 view.backing--;
 view.capacity=512;
 assert(!n12_v0113_foreground(1,&view,limits,1,cmd,capture,&out));
 assert(!n12_v0113_context(&now));
 n12_v0113_start();
 assert(!n12_v0113_foreground(1,NULL,limits,1,cmd,capture,&out));
 assert(!n12_v0113_context(&now));
 /* All nine groups must reach the wire without changing stock records. */
 const unsigned ids[]={0x201,0x420,0x265,0x433,0x285,0x400,0x460,0x2a0,0x295};
 const unsigned dlcs[]={8,8,2,8,3,8,8,4,7};
 uint32_t long_limits[9]={5000,5000,5000,5000,5000,5000,5000,5000,5000};
 n12_v0113_ticks=10000;
 n12_v0113_start();
 for(unsigned j=0;j<9;j++){
  memset(r,0,sizeof r);r[0]=(uint8_t)ids[j];r[1]=(uint8_t)(ids[j]>>8);r[10]=(uint8_t)dlcs[j];
  for(unsigned k=0;k<dlcs[j];k++)r[11+k]=(uint8_t)(j*8+k+1);
  memcpy(copy,r,sizeof r);n12_v0113_observe_record(r);assert(!memcmp(r,copy,sizeof r));
 }
 unsigned seen=0;
 for(unsigned j=0;j<17;j++){
  n12_v0113_ticks=10000+j*100;
  assert(n12_v0113_report(long_limits,0,1,cmd,capture,&out));
  unsigned slot=out.data[6]&0x7fu;assert(slot<9 && (out.data[6]&0x80u));
  assert(out.data[7]==j);
  uint8_t sum=0;for(unsigned k=1;k<16;k++)sum+=out.data[k];assert(sum==out.data[16]);
  seen|=1u<<slot;
  for(unsigned k=0;k<dlcs[slot];k++)assert(out.data[8+k]==slot*8+k+1);
  for(unsigned k=dlcs[slot];k<8;k++)assert(out.data[8+k]==0);
 }
 assert(seen==0x1ff);
 assert(n12_v0113_ticks==11600);
 /* Expire every source while stock UART is busy, then drain invalidations. */
 n12_v0113_ticks=16000;
 calls=out.calls;
 assert(!n12_v0113_report(long_limits,1,1,cmd,capture,&out));
 assert(out.calls==calls);
 seen=0;
 for(unsigned j=0;j<9;j++){
  n12_v0113_ticks=16000+j*100;
  assert(n12_v0113_report(long_limits,0,1,cmd,capture,&out));
  unsigned slot=out.data[6]&0x7fu;
  assert(slot<9 && !(out.data[6]&0x80u) && !(seen&(1u<<slot)));
  seen|=1u<<slot;
  for(unsigned k=8;k<16;k++)assert(out.data[k]==0);
 }
 assert(seen==0x1ff);
 n12_v0113_ticks+=100;
 assert(!n12_v0113_report(long_limits,0,1,cmd,capture,&out));
 n12_v0113_stop();
 /* Independent freshness: refreshing one source must not revive others. */
 n12_v0113_ticks=20000;
 n12_v0113_start();
 for(unsigned j=0;j<9;j++){
  memset(r,0,sizeof r);r[0]=(uint8_t)ids[j];r[1]=(uint8_t)(ids[j]>>8);r[10]=(uint8_t)dlcs[j];
  r[11]=0x55;n12_v0113_observe_record(r);
 }
 n12_v0113_ticks=26000;
 memset(r,0,sizeof r);r[0]=1;r[1]=2;r[10]=8;r[11]=0x66;
 n12_v0113_observe_record(r);
 seen=0;
 for(unsigned j=0;j<17;j++){
  n12_v0113_ticks=26000+j*100;
  n12_v0113_observe_record(r);
  if(!n12_v0113_report(long_limits,0,1,cmd,capture,&out))continue;
  unsigned slot=out.data[6]&0x7fu;
  assert(slot==0 && (out.data[6]&0x80u) && out.data[8]==0x66);
  seen++;
 }
 assert(seen>0);
 n12_v0113_stop();
 printf("V0113 state/report: clock wrap, loss, stale zeroing, stock priority and enqueue transaction passed\n");
 return 0;
}
