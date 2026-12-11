#include "n12_spi_trace.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
typedef struct {
 unsigned polls,writes,reads,pre,post,starts,ends,ok;
 unsigned tx_wait,rx_wait,phase,fail_index,fail_kind;
 uint8_t wire[15],first,second;
} Mock;
static uint32_t status(void *ctx){
 Mock *m=ctx;m->polls++;
 if(m->phase==0){
  if(m->fail_kind==1&&m->writes==m->fail_index)return 0;
  if(m->fail_kind==2&&m->writes==m->fail_index)return 3;
  if(m->tx_wait){m->tx_wait--;return 0;}
  return 2;
 }
 if(m->fail_kind==3&&m->writes-1==m->fail_index)return 0;
 if(m->rx_wait){m->rx_wait--;return 0;}
 return 1;
}
static void write_byte(void *ctx,uint8_t v){
 Mock *m=ctx;assert(!m->phase&&m->writes<15);
 m->wire[m->writes++]=v;m->phase=1;
}
static uint8_t read_byte(void *ctx){
 Mock *m=ctx;assert(m->phase);m->phase=0;m->reads++;return 0x55;
}
static int prepare(void *ctx,uint8_t a,uint8_t b){
 Mock *m=ctx;m->starts++;m->first=a;m->second=b;return m->fail_kind!=4;
}
static int before(void *ctx,unsigned j){
 Mock *m=ctx;assert(j==m->pre&&j==m->writes);m->pre++;return !(m->fail_kind==5&&j==m->fail_index);
}
static int after(void *ctx,unsigned j){
 Mock *m=ctx;assert(j==m->post&&j+1==m->reads);m->post++;return !(m->fail_kind==6&&j==m->fail_index);
}
static void finish(void *ctx,int ok){Mock *m=ctx;m->ends++;m->ok=ok!=0;}
int main(void){
 N12LcdFrames frames={0};N12SpiPacket p,old;
 for(unsigned j=0;j<14;j++){frames.spi[j]=(uint8_t)j;frames.indicators[j]=(uint8_t)(j+30);frames.segments[j]=(uint8_t)(j+60);}
 const uint8_t commands[]={0x80,0x90,0};
 for(unsigned k=0;k<256;k++){
  memset(&p,0xa5,sizeof p);old=p;
  int valid=k>=2&&k<=10;
  assert(n12_spi_packet(&frames,k,1,&p)==valid);
  if(!valid){assert(!memcmp(&p,&old,sizeof p));continue;}
  unsigned type=(k-2)%3;
  assert(p.first==(type==2?2:0)&&p.second==4&&p.length==15&&p.wire[0]==commands[type]);
  for(unsigned j=0;j<14;j++)assert(p.wire[j+1]==j+30*type);
 }
 old=p;assert(!n12_spi_packet(&frames,2,0,&p));assert(!memcmp(&p,&old,sizeof p));
 assert(!n12_spi_packet(0,2,1,&p));assert(!n12_spi_packet(&frames,2,1,0));
 Mock m={0};N12SpiBus bus={&m,status,write_byte,read_byte};
 N12SpiPhases hooks={&m,prepare,before,after,finish};
 N12SpiState state={0};
 for(unsigned k=2;k<=10;k++){
  assert(n12_spi_packet(&frames,k,1,&p));
  memset(&m,0,sizeof m);m.tx_wait=3;m.rx_wait=3;
  assert(n12_spi_transfer(&state,&bus,&hooks,&p,4,1)==N12_SPI_OK);
  assert(!state.fault&&m.starts==1&&m.ends==1&&m.ok);
  assert(m.pre==15&&m.post==15&&m.writes==15&&m.reads==15&&m.polls==36);
  assert(m.first==p.first&&m.second==p.second&&!memcmp(m.wire,p.wire,15));
 }
 /* Inject every failure at every byte; no automatic retry or next write. */
 const N12SpiResult errors[]={N12_SPI_TX_TIMEOUT,N12_SPI_STALE_RX,N12_SPI_RX_TIMEOUT,N12_SPI_PHASE_FAILED,N12_SPI_PHASE_FAILED,N12_SPI_PHASE_FAILED};
 for(unsigned kind=1;kind<=6;kind++)for(unsigned index=0;index<15;index++){
  memset(&m,0,sizeof m);state=(N12SpiState){0};m.fail_kind=kind;m.fail_index=index;
  N12SpiResult actual=n12_spi_transfer(&state,&bus,&hooks,&p,3,1);
  if(actual!=errors[kind-1])fprintf(stderr,"SPI failure kind=%u index=%u actual=%d expected=%d\n",kind,index,(int)actual,(int)errors[kind-1]);
  assert(actual==errors[kind-1]);
  assert(state.fault&&m.starts==1&&m.ends==1&&!m.ok);
  unsigned expected=kind==4?0:index+(kind==3||kind==6);
  assert(m.writes==expected&&m.polls<=15*6);
  unsigned writes=m.writes,polls=m.polls;
  assert(n12_spi_transfer(&state,&bus,&hooks,&p,3,1)==N12_SPI_FAULT);
  assert(m.writes==writes&&m.polls==polls&&m.ends==1);
 }
 memset(&m,0,sizeof m);state=(N12SpiState){0};
 assert(n12_spi_transfer(&state,&bus,&hooks,&p,3,0)==N12_SPI_INVALID);
 assert(n12_spi_transfer(&state,&bus,&hooks,&p,0,1)==N12_SPI_INVALID);
 p.second=5;
 assert(n12_spi_transfer(&state,&bus,&hooks,&p,3,1)==N12_SPI_INVALID);
 assert(!m.starts&&!m.writes&&!m.polls&&!state.fault);
 /* Cycle includes one auxiliary packet and a separate reset call. */
 N12SpiSchedule sched={0};
 const uint8_t aux[]={0x12,0x34,0x56};
 const uint8_t order[]={0x49,0x80,0x90,0,0x80,0x90,0,0x80,0x90,0};
 for(unsigned j=0;j<11000;j++){
  memset(&p,0xa5,sizeof p);old=p;
  unsigned phase=j%11;
  assert(n12_spi_schedule(&sched,&frames,aux,1,&p)==(phase<10));
  if(phase==10){assert(!sched.phase&&!memcmp(&p,&old,sizeof p));continue;}
  assert(p.wire[0]==order[phase]);
  assert(p.length==(phase?15:4));
  if(!phase)assert(p.first==0&&p.second==3&&!memcmp(p.wire+1,aux,3));
  memset(&m,0,sizeof m);
  assert(n12_spi_transfer(&state,&bus,&hooks,&p,1,1)==N12_SPI_OK);
  assert(m.writes==p.length&&m.reads==p.length&&m.ends==1&&m.ok);
 }
 for(unsigned phase=0;phase<=10;phase++){
  sched.phase=phase;old=p;
  assert(!n12_spi_schedule(&sched,&frames,aux,0,&p));
  assert(!sched.phase&&!memcmp(&p,&old,sizeof p));
 }
 assert(!n12_spi_schedule(&sched,&frames,0,1,&p));
 assert(!n12_spi_schedule(0,&frames,aux,1,&p));
 /* Golden call sequence from 41a4..429e. */
 for(unsigned k=1;k<=4;k++){
  sched.phase=k-1;
  assert(n12_spi_schedule(&sched,&frames,aux,1,&p));
  N12TraceEvent trace[N12_TRACE_MAX];
  unsigned n=n12_spi_trace(&p,trace);
  assert(n==14u+5u*(p.length-1u));
  const uint8_t prefix_kind[]={0,k==4?1:0,0,2,3,2,1,2,0,k==1?0:1};
  const uint8_t prefix_value[]={64,16,4,20,p.wire[0],40,64,40,16,4};
  for(unsigned j=0;j<10;j++)assert(trace[j].kind==prefix_kind[j]&&trace[j].value==prefix_value[j]);
  for(unsigned j=1;j<p.length;j++){
   unsigned pos=10+5*(j-1);
   const uint8_t kind[]={0,3,2,1,2},value[]={64,p.wire[j],20,64,40};
   for(unsigned m=0;m<5;m++)assert(trace[pos+m].kind==kind[m]&&trace[pos+m].value==value[m]);
  }
  const uint8_t tail_kind[]={2,1,1,1},tail_value[]={60,16,4,64};
  for(unsigned j=0;j<4;j++)assert(trace[n-4+j].kind==tail_kind[j]&&trace[n-4+j].value==tail_value[j]);
 }
 /* The periodic event wrapper is independent of physical timing. */
 assert(N12_SPI_EVENT_MS*N12_SPI_CYCLE_EVENTS==550);
 sched.phase=0;
 for(unsigned mode=0;mode<256;mode++){
  sched.phase=0;old=p;
  assert(!n12_spi_event(&sched,&frames,n12_spi_initial_aux,1,0,(uint8_t)mode,&p));
  assert(!sched.phase&&!memcmp(&p,&old,sizeof p));
  int enabled=mode<128;
  assert(n12_spi_event(&sched,&frames,n12_spi_initial_aux,1,1,(uint8_t)mode,&p)==enabled);
  assert(sched.phase==(unsigned)enabled);
  if(enabled){
   const uint8_t initial[]={0x49,0x0c,0x06,0x02};
   assert(p.length==4&&!memcmp(p.wire,initial,4));
   old=p;
   assert(!n12_spi_event(&sched,&frames,n12_spi_initial_aux,1,1,128,&p));
   assert(sched.phase==1&&!memcmp(&p,&old,sizeof p));
   assert(n12_spi_event(&sched,&frames,n12_spi_initial_aux,1,1,0,&p)&&p.wire[0]==0x80);
  }else assert(!memcmp(&p,&old,sizeof p));
  old=p;
  assert(!n12_spi_event(&sched,&frames,n12_spi_initial_aux,0,0,128,&p));
  assert(!sched.phase&&!memcmp(&p,&old,sizeof p));
 }
 puts("SPI 50-tick event: all 256 mode bytes passed");
 puts("SPI scheduler: 1000 complete cycles passed");
 puts("SPI: selector domain, 9 packet transactions, 90 injected failures passed");
}
