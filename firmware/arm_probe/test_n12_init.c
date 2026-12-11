#include <assert.h>
#include <stdio.h>
#include "n12_init.h"
typedef struct {int board,isolated,clock,ack,request,fail_enter,fail_exit,fail_config;unsigned reads,requests,configs;} Mock;
static int qualified(void *p){return ((Mock*)p)->board;}
static int isolate(void *p){return ((Mock*)p)->isolated;}
static int clock_ready(void *p){return ((Mock*)p)->clock;}
static void request(void *p,int v){Mock*m=p;assert(m->isolated);m->request=v;m->requests++;if(v?!m->fail_enter:!m->fail_exit)m->ack=v;}
static int ack(void *p){Mock*m=p;m->reads++;return m->ack;}
static int config(void *p,uint32_t btr){Mock*m=p;assert(m->isolated&&m->ack&&btr==0x803c0007u);m->configs++;return !m->fail_config;}
int main(void){
 Mock m={0};N12InitOps o={&m,qualified,isolate,clock_ready,request,ack,config};
 assert(n12_init_passive(&o,0)==N12_INIT_INVALID);
 assert(n12_init_passive(&o,4)==N12_INIT_BOARD);
 m.board=1;assert(n12_init_passive(&o,4)==N12_INIT_ISOLATION);
 m.isolated=1;assert(n12_init_passive(&o,4)==N12_INIT_CLOCK);
 assert(!m.requests);
 m.clock=1;m.fail_enter=1;assert(n12_init_passive(&o,4)==N12_INIT_ENTER);assert(m.reads==4&&!m.configs);
 m.fail_enter=0;m.fail_config=1;assert(n12_init_passive(&o,4)==N12_INIT_CONFIG);assert(m.request==1);
 m.fail_config=0;m.fail_exit=1;assert(n12_init_passive(&o,4)==N12_INIT_EXIT);assert(m.request==1);
 m.fail_exit=0;assert(n12_init_passive(&o,4)==N12_INIT_OK);assert(!m.request&&!m.ack);
 puts("N12 passive startup policy: all 8 scenarios passed");return 0;
}
