#include "n12_spi.h"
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
  assert(p.first==(type==2?2:0)&&p.second==4&&p.wire[0]==commands[type]);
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
 puts("SPI: selector domain, 9 packet transactions, 90 injected failures passed");
}
