#ifndef N12_RUNTIME_H
#define N12_RUNTIME_H
#include <stdatomic.h>
#include "n12_hal_io.h"

/* Single producer and single consumer per queue.
 * Cortex-M4 lock-free byte atomics; verify on target toolchain. */
_Static_assert(ATOMIC_CHAR_LOCK_FREE == 2, "byte atomics must be lock-free");
typedef struct { uint8_t bytes[20]; uint32_t tick; } N12Sample;
#define N12_QUEUE(name,T,N) \
typedef struct { T data[N]; atomic_uchar head,tail; } name; \
static inline void name##_init(name *q){atomic_init(&q->head,0);atomic_init(&q->tail,0);} \
static inline int name##_push(name *q,T v){ \
 unsigned h=atomic_load_explicit(&q->head,memory_order_relaxed); \
 unsigned next=(h+1u)&((N)-1u); \
 if(next==atomic_load_explicit(&q->tail,memory_order_acquire))return 0; \
 q->data[h]=v;atomic_store_explicit(&q->head,next,memory_order_release);return 1;} \
static inline int name##_pop(name *q,T *v){ \
 unsigned t=atomic_load_explicit(&q->tail,memory_order_relaxed); \
 if(t==atomic_load_explicit(&q->head,memory_order_acquire))return 0; \
 *v=q->data[t];atomic_store_explicit(&q->tail,(t+1u)&((N)-1u),memory_order_release);return 1;}
N12_QUEUE(N12CanQueue,N12Sample,16)
N12_QUEUE(N12ByteQueue,uint8_t,128)
#undef N12_QUEUE
/* Borrowed CAN record: only the single consumer may release it.
 * Producer cannot reuse the slot until tail is published. Do not retain
 * the pointer after release, queue flush, or runtime reset. */
static inline const N12Sample *n12_can_peek(const N12CanQueue *q){
 unsigned t=atomic_load_explicit(&q->tail,memory_order_relaxed);
 if(t==atomic_load_explicit(&q->head,memory_order_acquire))return 0;
 return &q->data[t];
}
static inline void n12_can_consume(N12CanQueue *q){
 unsigned t=atomic_load_explicit(&q->tail,memory_order_relaxed);
 atomic_store_explicit(&q->tail,(t+1u)&15u,memory_order_release);
}

/* Injected register access enables mock tests. No startup or IRQ enabling. */
typedef struct {
 void *ctx;
 uint32_t (*read)(void *,uintptr_t);
 void (*write)(void *,uintptr_t,uint32_t);
} N12Bus;
enum {N12_CAN_BASE=0x40006400,N12_UART_BASE=0x40013800,N12_TIM_BASE=0x40000800};
typedef struct {
 N12CanQueue can;
 N12ByteQueue rx,tx;
 atomic_uint tick;
 atomic_uint can_dropped,uart_dropped,uart_errors;
} N12Runtime;
_Static_assert(ATOMIC_INT_LOCK_FREE==2,"tick must be lock-free");
static inline void n12_runtime_init(N12Runtime *s){
 N12CanQueue_init(&s->can);N12ByteQueue_init(&s->rx);N12ByteQueue_init(&s->tx);
 atomic_init(&s->tick,0);atomic_init(&s->can_dropped,0);atomic_init(&s->uart_dropped,0);atomic_init(&s->uart_errors,0);
}
/* One FIFO0 entry per call; no unbounded ISR loops. */
static inline int n12_can_step(N12Runtime *s,const N12Bus *b){
 uintptr_t a=N12_CAN_BASE;
 uint32_t fifo=b->read(b->ctx,a+0x0c);
 /* Candidate bxCAN W1C overrun flag; count observed loss episodes, not frames. */
 if(fifo&16u){
  atomic_fetch_add_explicit(&s->can_dropped,1,memory_order_relaxed);
  b->write(b->ctx,a+0x0c,16u);
 }
 if(!(fifo&3u))return 0;
 uint32_t id=b->read(b->ctx,a+0x1b0),dlc=b->read(b->ctx,a+0x1b4);
 uint32_t lo=b->read(b->ctx,a+0x1b8),hi=b->read(b->ctx,a+0x1bc);
 /* Preserve invalid-frame semantics: rejected frames do not count as
  * software overflow, even when the ring is full. */
 if(!(id&6u)&&(dlc&15u)<=8u){
  N12CanQueue *q=&s->can;
  unsigned head=atomic_load_explicit(&q->head,memory_order_relaxed),next=(head+1u)&15u;
  if(next==atomic_load_explicit(&q->tail,memory_order_acquire))
   atomic_fetch_add_explicit(&s->can_dropped,1,memory_order_relaxed);
  else{
   N12Sample *v=&q->data[head];
   v->tick=atomic_load_explicit(&s->tick,memory_order_relaxed);
   n12_can_record(id,dlc,lo,hi,v->bytes);
   atomic_store_explicit(&q->head,next,memory_order_release);
  }
 }
 b->write(b->ctx,a+0x0c,1u<<5); /* release FIFO0; no read-modify-write */
 return 1;
}
static inline void n12_uart_step(N12Runtime *s,const N12Bus *b){
 uintptr_t a=N12_UART_BASE;
 uint32_t st=b->read(b->ctx,a);
 uint8_t c;
 if(st&15u)atomic_fetch_add_explicit(&s->uart_errors,1,memory_order_relaxed);
 if(st&0x2fu){
  uint32_t d=b->read(b->ctx,a+4);
  if(n12_uart_rx(st,d,&c)&&!N12ByteQueue_push(&s->rx,c))atomic_fetch_add_explicit(&s->uart_dropped,1,memory_order_relaxed);
 }
 if(n12_uart_tx_ready(st)&&N12ByteQueue_pop(&s->tx,&c))b->write(b->ctx,a+4,c);
}
/* An empty software queue is insufficient: the shift register must
 * also report transmission complete. Caller masks UART IRQ and owns TX. */
static inline int n12_uart_idle_locked(const N12Runtime *s,const N12Bus *b){
 if(atomic_load_explicit(&s->tx.head,memory_order_acquire)!=
    atomic_load_explicit(&s->tx.tail,memory_order_relaxed))return 0;
 return !!(b->read(b->ctx,N12_UART_BASE)&0x40u);
}
/* TX IRQ ownership: foreground enqueue and IRQ enable must execute
 * under the same platform critical section (UART IRQ masked).
 * ISR disables TXE only after observing an empty queue.
 * Callback changes only TXE enable, preserving other UART control bits. */
typedef void (*N12TxIrq)(void *,int);
static inline int n12_uart_enqueue_locked(N12Runtime *s,uint8_t c,
 void *ctx,N12TxIrq irq){
 if(!N12ByteQueue_push(&s->tx,c))return 0;
 irq(ctx,1);
 return 1;
}
static inline void n12_uart_irq_step(N12Runtime *s,const N12Bus *b,N12TxIrq irq){
 n12_uart_step(s,b);
 if(atomic_load_explicit(&s->tx.head,memory_order_acquire)==
    atomic_load_explicit(&s->tx.tail,memory_order_relaxed))irq(b->ctx,0);
}
/* UIF is cleared using write-zero semantics; verify on actual silicon. */
static inline void n12_timer_step(N12Runtime *s,const N12Bus *b){
 uintptr_t a=N12_TIM_BASE+0x10;
 if(b->read(b->ctx,a)&1u){
  b->write(b->ctx,a,~UINT32_C(1));
  atomic_fetch_add_explicit(&s->tick,1,memory_order_relaxed);
 }
}
#endif
