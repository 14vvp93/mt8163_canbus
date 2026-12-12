#include "n12_stock_transport.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct {uint32_t ctrl,status,data;unsigned writes,reads;} Mock;
static uint32_t rd(void *p,uintptr_t a){
 Mock *m=p;
 if(a==N12_UART_BASE+0xc)return m->ctrl;
 if(a==N12_UART_BASE)return m->status;
 assert(a==N12_UART_BASE+4);m->reads++;return m->data;
}
static void wr(void *p,uintptr_t a,uint32_t v){
 Mock *m=p;assert(a==N12_UART_BASE+0xc);m->ctrl=v;m->writes++;
}
static void feed(N12Runtime *r,const uint8_t *p,unsigned n){
 for(unsigned i=0;i<n;i++)assert(N12ByteQueue_push(&r->rx,p[i]));
}
int main(void){
 N12Runtime r;n12_runtime_init(&r);N12StockTransport t;n12_stock_transport_init(&t,&r);
 N12StockRequest out={0};uint8_t data[60],wire[64],c;
 for(unsigned n=1;n<=60;n++)for(unsigned type=0;type<256;type++){
  for(unsigned i=0;i<n;i++)data[i]=(uint8_t)(type+i);
  unsigned k=n12_stock_uart_encode(2,1,(uint8_t)type,data,n,wire,sizeof wire);
  assert(k==n+4);feed(&r,wire,k);
  assert(n12_stock_transport_poll_locked(&t,&r,k-1,&out)==N12_RX_MORE);
  assert(n12_stock_transport_poll_locked(&t,&r,1,&out)==N12_RX_FRAME);
  assert(out.type==type&&out.length==n&&!memcmp(out.data,data,n));
 }
 for(unsigned len=0;len<256;len++)if(len<4||len>63){
  uint8_t invalid[]={0xfd,(uint8_t)len};feed(&r,invalid,2);
  assert(n12_stock_transport_poll_locked(&t,&r,2,&out)==N12_RX_BAD);
 }
 unsigned n=n12_stock_uart_encode(2,1,0x85,data,2,wire,sizeof wire);
 wire[n-1]^=1;feed(&r,wire,n);
 assert(n12_stock_transport_poll_locked(&t,&r,n,&out)==N12_RX_BAD);
 wire[n-1]^=1;
 feed(&r,wire,3);assert(n12_stock_transport_poll_locked(&t,&r,3,&out)==N12_RX_MORE);
 feed(&r,wire+3,n-3);atomic_fetch_add(&r.uart_dropped,1);
 assert(n12_stock_transport_poll_locked(&t,&r,127,&out)==N12_RX_GAP);
 assert(!N12ByteQueue_pop(&r.rx,&c));
 feed(&r,wire,n);assert(n12_stock_transport_poll_locked(&t,&r,n,&out)==N12_RX_FRAME);
 Mock m={0};N12Bus bus={&m,rd,wr};
 feed(&r,wire,2);assert(n12_stock_transport_poll_locked(&t,&r,2,&out)==N12_RX_MORE);
 m.status=0x28;n12_uart_step(&r,&bus);assert(m.reads==1&&atomic_load(&r.uart_errors)==1);
 feed(&r,wire+2,n-2);
 assert(n12_stock_transport_poll_locked(&t,&r,127,&out)==N12_RX_GAP);
 feed(&r,wire,n);assert(n12_stock_transport_poll_locked(&t,&r,n,&out)==N12_RX_FRAME);
 feed(&r,wire,2);n12_stock_transport_gap_locked(&t,&r);
 assert(n12_stock_transport_poll_locked(&t,&r,127,&out)==N12_RX_MORE);
 N12StockBatch batch={0};batch.can3f0=1;
 uint8_t press=0x31,release=0;
 n12_stock_message(&batch,0x12,&release,1);n12_stock_message(&batch,0x12,&press,1);
 for(unsigned i=0;i<120;i++)assert(N12ByteQueue_push(&r.tx,(uint8_t)i));
 unsigned head=atomic_load(&r.tx.head);
 assert(!n12_stock_batch_enqueue_locked(&r,&bus,2,0,&batch));
 assert(atomic_load(&r.tx.head)==head&&!m.writes);
 for(unsigned i=0;i<110;i++)assert(N12ByteQueue_pop(&r.tx,&c)&&c==i);
 assert(n12_stock_batch_enqueue_locked(&r,&bus,2,0,&batch));
 assert(atomic_load(&r.tx.head)==2&&m.ctrl==128&&m.writes==1);
 for(unsigned i=110;i<120;i++)assert(N12ByteQueue_pop(&r.tx,&c)&&c==i);
 for(unsigned i=0;i<2;i++){
  for(unsigned j=0;j<5;j++)assert(N12ByteQueue_pop(&r.tx,&wire[j]));
  assert(n12_stock_uart_validate(2,0,0x12,wire,5)&&wire[3]==(i?press:release));
 }
 assert(!N12ByteQueue_pop(&r.tx,&c));
 head=atomic_load(&r.tx.head);
 batch.messages[1].length=11;
 assert(!n12_stock_batch_enqueue_locked(&r,&bus,2,0,&batch));
 assert(atomic_load(&r.tx.head)==head&&m.writes==1);
 batch=(N12StockBatch){0};batch.can3f0=1;
 assert(!n12_stock_batch_enqueue_locked(&r,&bus,2,0,&batch));
 for(unsigned i=0;i<7;i++)n12_stock_message(&batch,0x40,data,10);
 assert(n12_stock_batch_enqueue_locked(&r,&bus,1,0,&batch));
 for(unsigned i=0;i<7;i++){
  for(unsigned j=0;j<14;j++)assert(N12ByteQueue_pop(&r.tx,&wire[j]));
  assert(n12_stock_uart_validate(1,0,0x40,wire,14));
 }
 assert(!N12ByteQueue_pop(&r.tx,&c));
 /* Exhaust ring positions and occupancy for all framing profiles.
  * Compare each successful batch against the unchanged encoder. */
 for(unsigned mode=1;mode<=2;mode++)for(unsigned flag=0;flag<2;flag++)
 for(unsigned start=0;start<128;start++)for(unsigned fill=0;fill<128;fill++){
  n12_runtime_init(&r);
  atomic_store(&r.tx.head,start);atomic_store(&r.tx.tail,start);
  for(unsigned i=0;i<fill;i++)assert(N12ByteQueue_push(&r.tx,(uint8_t)i));
  batch=(N12StockBatch){0};
  n12_stock_message(&batch,0x28,data,10);
  n12_stock_message(&batch,0x12,&press,1);
  n12_stock_message(&batch,0x69,data,0);
  uint8_t expected[42];unsigned used=0;
  for(unsigned i=0;i<batch.count;i++){
   N12StockMessage *msg=&batch.messages[i];
   unsigned k=n12_stock_uart_encode((uint8_t)mode,(uint8_t)flag,msg->type,msg->data,msg->length,expected+used,sizeof expected-used);
   assert(k);used+=k;
  }
  unsigned writes=m.writes;head=atomic_load(&r.tx.head);
  int ok=n12_stock_batch_enqueue_locked(&r,&bus,(uint8_t)mode,(uint8_t)flag,&batch);
  assert(ok==(used<=127-fill));
  assert(m.writes==writes+(unsigned)ok);
  if(!ok)assert(atomic_load(&r.tx.head)==head);
  for(unsigned i=0;i<fill;i++)assert(N12ByteQueue_pop(&r.tx,&c)&&c==(uint8_t)i);
  if(ok)for(unsigned i=0;i<used;i++)assert(N12ByteQueue_pop(&r.tx,&c)&&c==expected[i]);
  assert(!N12ByteQueue_pop(&r.tx,&c));
 }
 puts("Stock transport: 15360 FD frames, bounds, gap recovery, atomic batches passed");
}
