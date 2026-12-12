#ifndef N12_STOCK_TRANSPORT_H
#define N12_STOCK_TRANSPORT_H
#include "n12_core.h"
#include "n12_stock_service.h"
/* Explicit stock FD RX only, no raw reset recognizer, no command execution.
 * Reject zero payload (stock path unresolved), malformed length/checksum.
 * No auto-detection, timeout or inter-byte timestamps. */
typedef struct {uint8_t type,length,data[60];} N12StockRequest;
typedef struct {
 N12StockRequest request;
 uint8_t state,pos,sum;
} N12StockRx;
enum {N12_RX_MORE=0,N12_RX_FRAME=1,N12_RX_BAD=-1,N12_RX_GAP=-2};
static inline int n12_stock_rx_byte(N12StockRx *p,uint8_t c,N12StockRequest *out){
 switch(p->state){
 case 0:if(c==0xfd)p->state=1;return N12_RX_MORE;
 case 1:
  if(c<4||c>63){p->state=0;return N12_RX_BAD;}
  p->request.length=(uint8_t)(c-3);p->pos=0;p->sum=c;p->state=2;return N12_RX_MORE;
 case 2:p->request.type=c;p->sum+=c;p->state=3;return N12_RX_MORE;
 case 3:
  p->request.data[p->pos++]=c;p->sum+=c;
  if(p->pos==p->request.length)p->state=4;
  return N12_RX_MORE;
 case 4:
  p->state=0;
  if(c!=p->sum)return N12_RX_BAD;
  *out=p->request;return N12_RX_FRAME;
 default:p->state=0;return N12_RX_BAD;
 }
}
typedef struct {N12StockRx rx;unsigned dropped,errors;} N12StockTransport;
static inline void n12_stock_transport_init(N12StockTransport *s,const N12Runtime *r){
 *s=(N12StockTransport){0};
 s->dropped=atomic_load_explicit(&r->uart_dropped,memory_order_relaxed);
 s->errors=atomic_load_explicit(&r->uart_errors,memory_order_relaxed);
}
/* UART IRQ masked, single foreground owner. Discard all buffered bytes on
 * known discontinuity; a queued byte does not carry a gap position. */
static inline void n12_stock_transport_gap_locked(N12StockTransport *s,N12Runtime *r){
 atomic_store_explicit(&r->rx.tail,atomic_load_explicit(&r->rx.head,memory_order_acquire),memory_order_release);
 n12_stock_transport_init(s,r);
}
static inline int n12_stock_transport_poll_locked(N12StockTransport *s,N12Runtime *r,unsigned budget,N12StockRequest *out){
 if(!s||!r||!out)return N12_RX_BAD;
 if(s->dropped!=atomic_load_explicit(&r->uart_dropped,memory_order_relaxed)||
    s->errors!=atomic_load_explicit(&r->uart_errors,memory_order_relaxed)){
  n12_stock_transport_gap_locked(s,r);return N12_RX_GAP;
 }
 uint8_t c;
 while(budget--&&N12ByteQueue_pop(&r->rx,&c)){
  int result=n12_stock_rx_byte(&s->rx,c,out);
  if(result)return result;
 }
 return N12_RX_MORE;
}
/* Only UART candidates; can3f0 is NOT transmitted by this function.
 * Validate entire batch before publishing. UART IRQ masked by caller.
 * A failure leaves queue and TXE untouched. Caller owns retry/drop policy. */
static inline int n12_stock_batch_enqueue_locked(N12Runtime *r,const N12Bus *bus,uint8_t mode,uint8_t flag,const N12StockBatch *b){
 if(!r||!bus||!bus->read||!bus->write||!b||!b->count||b->count>7)return 0;
 if(mode!=1&&mode!=2)return 0;
 unsigned used=0;
 for(unsigned i=0;i<b->count;i++){
  const N12StockMessage *m=&b->messages[i];
  if(m->length>sizeof m->data)return 0;
  used+=m->length+((mode==2&&!flag&&m->type==0x28)?2u:4u);
 }
 N12ByteQueue *q=&r->tx;
 unsigned head=atomic_load_explicit(&q->head,memory_order_relaxed);
 unsigned tail=atomic_load_explicit(&q->tail,memory_order_acquire);
 if(used>((tail-head-1u)&127u))return 0;
 /* Preflight complete: one small frame at a time, unpublished ring slots.
  * The producer owns free slots; the single release store commits all. */
 uint8_t wire[14];unsigned pos=head;
 for(unsigned i=0;i<b->count;i++){
  const N12StockMessage *m=&b->messages[i];
  unsigned n=n12_stock_uart_encode(mode,flag,m->type,m->data,m->length,wire,sizeof wire);
  for(unsigned j=0;j<n;j++)q->data[(pos++)&127u]=wire[j];
 }
 atomic_store_explicit(&q->head,pos&127u,memory_order_release);
 n12_reg_uart_txe(bus,1);return 1;
}
#endif
