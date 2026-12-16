#include "n12_recovery.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "n12_test_trace.h"
typedef struct {uint32_t ctrl;} Mock;
static uint32_t rd(void *p,uintptr_t a){assert(a==N12_UART_BASE+0xc);return ((Mock*)p)->ctrl;}
static void wr(void *p,uintptr_t a,uint32_t v){assert(a==N12_UART_BASE+0xc);((Mock*)p)->ctrl=v;}
static unsigned compare(N12Runtime *r,const N12StockBatch *b){
 unsigned total=0;uint8_t c;
 trace_byte(b->count);
 for(unsigned j=0;j<b->count;j++){
  const N12StockMessage *m=&b->messages[j];uint8_t wire[14];
  unsigned n=n12_stock_uart_encode(2,0,m->type,m->data,m->length,wire,sizeof wire);
  assert(n);trace_byte(n);
  for(unsigned k=0;k<n;k++){assert(N12ByteQueue_pop(&r->tx,&c)&&c==wire[k]);trace_byte(c);total++;}
 }
 assert(!N12ByteQueue_pop(&r->tx,&c));return total;
}
int main(int argc,char **argv){
 trace_open(argc,argv);
 N12Runtime r;N12Recovery s;N12QualifiedKeys reference;Mock m={0};N12Bus bus={&m,rd,wr};
 N12StockBatch expected={0};N12LcdFrames base={0};N12LcdOutput a={0},b={0};
 const uint8_t aux[]={12,6,2};
 n12_runtime_init(&r);n12_rec_init_locked(&s,&r,0,20);
 assert(n12_rec_rearm_locked(&s,&r,&bus,1,0));
 n12_qkeys_init(&reference,0);n12_qkeys_qualify(&reference,0);
 /* Synthetic ordered stream, includes all archived MS IDs and extra stock
  * handlers. No timing or physical calibration inferred from this stream. */
 const uint16_t ids[]={0x023,0x201,0x265,0x285,0x400,0x401,0x420,0x433,0x460,0x4f3,0x4f4,0x4fa,0x501,0x511,0x2a0,0x43e,0x445,0x470,0x295};
 const uint8_t dlcs[]={1,8,2,3,8,1,8,8,8,8,8,3,3,3,4,8,8,8,7};
 uint32_t rng=1;unsigned total=0;
 for(unsigned j=0;j<20000;j++){
  unsigned k=j%19;uint32_t tick=UINT32_MAX-100+j;
  N12Sample v={0};v.tick=tick;v.bytes[0]=(uint8_t)ids[k];v.bytes[1]=(uint8_t)(ids[k]>>8);v.bytes[10]=dlcs[k];
  for(unsigned z=0;z<dlcs[k];z++){rng=rng*1664525u+1013904223u;v.bytes[11+z]=(uint8_t)(rng>>24);}
  n12_qkeys_rx(&reference,ids[k],v.bytes+11,dlcs[k],tick,tick,&expected);
  assert(N12CanQueue_push(&r.can,v));
  assert(n12_rec_can_locked(&s,&r,&bus,tick)&&!s.fault);
  total+=compare(&r,&expected);
  unsigned mask=n12_qkeys_event(&reference,&base,aux,tick,j%2==0,j%5==0,7,&expected,&a);
  unsigned actual=n12_rec_event_locked(&s,&r,&bus,&base,aux,tick,j%2==0,j%5==0,7,&b);
  assert(mask==actual);trace_lcd(actual,&b);
  if(mask&1)assert(a.can_id==b.can_id&&!memcmp(a.can_data,b.can_data,8));
  if(mask&2)assert(a.spi.length==b.spi.length&&!memcmp(a.spi.wire,b.spi.wire,a.spi.length));
  total+=compare(&r,&expected);
 }
 assert(total>0&&s.vehicle.raw.valid==511);
 printf("Synthetic mixed replay: 20000 records, %u identical UART bytes, CAN/SPI candidates matched\n",total);
 trace_close();
}
