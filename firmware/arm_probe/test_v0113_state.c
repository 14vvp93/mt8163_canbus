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
 n12_v0113_ticks=299;
 assert(!n12_v0113_report(limits,0,1,cmd,capture,&out));
 n12_v0113_ticks=300;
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
 printf("V0113 state/report: clock wrap, loss, stale zeroing, stock priority and enqueue transaction passed\n");
 return 0;
}
