#ifndef N12_CORE_H
#define N12_CORE_H
#include "n12_init.h"
#include "n12_protocol.h"
#include "n12_registers.h"
/* Board callbacks qualify hardware, isolate CAN TX and prepare clocks/reset.
 * Caller masks all peripheral IRQs throughout startup. No NVIC or GPIO writes. */
typedef struct {
 N12Bus bus;
 void *board;
 int (*qualified)(void *);
 int (*isolate)(void *);
 int (*clocks_ready)(void *);
} N12CoreOps;
static inline int n12_core_qualified(void *p){N12CoreOps *o=p;return o->qualified(o->board);}
static inline int n12_core_isolate(void *p){N12CoreOps *o=p;return o->isolate(o->board);}
static inline int n12_core_clock(void *p){N12CoreOps *o=p;return o->clocks_ready(o->board);}
static inline void n12_core_request(void *p,int v){N12CoreOps *o=p;n12_reg_can_request(&o->bus,v);}
static inline int n12_core_ack(void *p){N12CoreOps *o=p;return n12_reg_can_ack(&o->bus);}
static inline int n12_core_config(void *p,uint32_t timing){
 N12CoreOps *o=p;
 return n12_reg_can_silent(&o->bus,timing)&&n12_reg_can_filter(&o->bus);
}
static inline N12InitResult n12_core_prepare(N12Runtime *s,N12CoreOps *o,unsigned budget){
 if(!s||!o||!o->bus.read||!o->bus.write||!o->qualified||!o->isolate||!o->clocks_ready||!budget)return N12_INIT_INVALID;
 N12InitOps init={o,n12_core_qualified,n12_core_isolate,n12_core_clock,n12_core_request,n12_core_ack,n12_core_config};
 N12InitResult result=n12_init_passive(&init,budget);
 if(result!=N12_INIT_OK)return result;
 n12_runtime_init(s);
 n12_reg_uart_prepare(&o->bus);
 n12_reg_timer_prepare(&o->bus);
 return n12_reg_prepared(&o->bus)?N12_INIT_OK:N12_INIT_CONFIG;
}
/* Only after successful preparation, with platform IRQs masked.
 * Physical CAN TX remains isolated; UART TXE starts disabled. */
static inline void n12_core_enable_sources(const N12Bus *b){
 n12_reg_bits(b,N12_CAN_BASE+0x14,0,1u<<1);
 b->write(b->ctx,N12_UART_BASE+0xc,0x202cu);
 b->write(b->ctx,N12_TIM_BASE+0x10,~UINT32_C(1));
 b->write(b->ctx,N12_TIM_BASE+0xc,1);
 b->write(b->ctx,N12_TIM_BASE,1);
}
/* Read back stable source enables before NVIC unmask. No status/data
 * reads that would acknowledge a peripheral event. */
static inline int n12_core_sources_ready(const N12Bus *b){
 return (b->read(b->ctx,N12_CAN_BASE+0x14)&2u)!=0&&
  b->read(b->ctx,N12_UART_BASE+0xc)==0x202cu&&
  b->read(b->ctx,N12_TIM_BASE+0xc)==1u&&
  b->read(b->ctx,N12_TIM_BASE)==1u;
}
static inline void n12_core_disable_sources(const N12Bus *b){
 n12_reg_bits(b,N12_CAN_BASE+0x14,1u<<1,0);
 b->write(b->ctx,N12_UART_BASE+0xc,0);
 b->write(b->ctx,N12_TIM_BASE+0xc,0);
 b->write(b->ctx,N12_TIM_BASE,0);
}
/* Only verify owned control fields. This does not establish physical
 * isolation, NVIC state or that the CAN controller itself is stopped. */
enum {N12_STOP_CAN_IRQ=1,N12_STOP_UART=2,N12_STOP_TIM_IRQ=4,N12_STOP_TIM_RUN=8};
static inline unsigned n12_core_stop_faults(const N12Bus *b){
 unsigned faults=0;
 if(b->read(b->ctx,N12_CAN_BASE+0x14)&2u)faults|=N12_STOP_CAN_IRQ;
 if(b->read(b->ctx,N12_UART_BASE+0xc))faults|=N12_STOP_UART;
 if(b->read(b->ctx,N12_TIM_BASE+0xc))faults|=N12_STOP_TIM_IRQ;
 if(b->read(b->ctx,N12_TIM_BASE))faults|=N12_STOP_TIM_RUN;
 return faults;
}
static inline int n12_core_enqueue_locked(N12Runtime *s,const N12Bus *b,uint8_t c){
 if(!N12ByteQueue_push(&s->tx,c))return 0;
 n12_reg_uart_txe(b,1);
 return 1;
}
static inline void n12_core_uart_step(N12Runtime *s,const N12Bus *b){
 n12_uart_step(s,b);
 if(atomic_load_explicit(&s->tx.head,memory_order_acquire)==
    atomic_load_explicit(&s->tx.tail,memory_order_relaxed))n12_reg_uart_txe(b,0);
}
/* Candidate N32G43x IRQ mapping. No physical NVIC access.
 * Platform must validate silicon and vector table before enabling. */
enum {N12_IRQ_TIM4=30,N12_IRQ_USART1=37,N12_IRQ_CAN_RX0=54};
typedef struct {
 void *ctx;
 void (*mask)(void *,unsigned);
 void (*clear_pending)(void *,unsigned);
 void (*priority)(void *,unsigned,unsigned);
 void (*unmask)(void *,unsigned);
} N12IrqOps;
static inline int n12_irq_valid(const N12IrqOps *o){
 return o&&o->mask&&o->clear_pending&&o->priority&&o->unmask;
}
/* Priority values are logical 4-bit levels; platform owns grouping. */
static inline int n12_core_irq_prepare(const N12IrqOps *o){
 if(!n12_irq_valid(o))return 0;
 const unsigned irq[]={N12_IRQ_CAN_RX0,N12_IRQ_USART1,N12_IRQ_TIM4};
 for(unsigned i=0;i<3;i++)o->mask(o->ctx,irq[i]);
 for(unsigned i=0;i<3;i++){
  o->clear_pending(o->ctx,irq[i]);
  o->priority(o->ctx,irq[i],i+2);
 }
 return 1;
}
static inline int n12_core_irq_enable(const N12IrqOps *o){
 if(!n12_irq_valid(o))return 0;
 o->unmask(o->ctx,N12_IRQ_CAN_RX0);
 o->unmask(o->ctx,N12_IRQ_USART1);
 o->unmask(o->ctx,N12_IRQ_TIM4);
 return 1;
}
/* Single startup entry; caller guarantees IRQs globally masked and
 * board callbacks validate vector routing before any NVIC operation. */
static inline N12InitResult n12_core_start(N12Runtime *s,N12CoreOps *o,const N12IrqOps *irq,unsigned budget){
 if(!n12_irq_valid(irq))return N12_INIT_INVALID;
 N12InitResult result=n12_core_prepare(s,o,budget);
 if(result!=N12_INIT_OK)return result;
 n12_core_irq_prepare(irq);
 n12_core_enable_sources(&o->bus);
 if(!n12_core_sources_ready(&o->bus)){
  /* Keep all candidate IRQs masked. Best-effort disable only the
   * sources owned by this startup; reset qualification is required. */
  n12_core_disable_sources(&o->bus);
  return N12_INIT_ACTIVATE;
 }
 n12_core_irq_enable(irq);
 return N12_INIT_OK;
}
static inline void n12_core_stop(const N12Bus *b,const N12IrqOps *irq){
 irq->mask(irq->ctx,N12_IRQ_CAN_RX0);
 irq->mask(irq->ctx,N12_IRQ_USART1);
 irq->mask(irq->ctx,N12_IRQ_TIM4);
 n12_core_disable_sources(b);
 irq->clear_pending(irq->ctx,N12_IRQ_CAN_RX0);
 irq->clear_pending(irq->ctx,N12_IRQ_USART1);
 irq->clear_pending(irq->ctx,N12_IRQ_TIM4);
}
/* ISR dispatch targets; platform vector wrappers supply the bound context. */
static inline int n12_core_can_isr(N12Runtime *s,const N12Bus *b){
 return n12_can_step(s,b);
}
static inline void n12_core_uart_isr(N12Runtime *s,const N12Bus *b){
 n12_core_uart_step(s,b);
}
static inline void n12_core_timer_isr(N12Runtime *s,const N12Bus *b){
 n12_timer_step(s,b);
}
/* Foreground only: bounded drain, preserving receive timestamps. */
typedef void (*N12Observe)(void *,const uint8_t *,unsigned,uint32_t);
static inline unsigned n12_core_drain(N12Runtime *s,void *ctx,N12Observe observe,unsigned budget){
 if(!observe)return 0;
 N12Sample sample;unsigned count=0;
 while(count<budget&&N12CanQueue_pop(&s->can,&sample)){
  observe(ctx,sample.bytes,20,sample.tick);count++;
 }
 return count;
}
/* Caller masks UART IRQ; publish entire frame with one release store. */
static inline int n12_core_enqueue_frame_locked(N12Runtime *s,const N12Bus *b,const uint8_t *data,unsigned n){
 if(!data||!n||n>127)return 0;
 N12ByteQueue *q=&s->tx;
 unsigned h=atomic_load_explicit(&q->head,memory_order_relaxed);
 unsigned t=atomic_load_explicit(&q->tail,memory_order_acquire);
 if(n>((t-h-1u)&127u))return 0;
 for(unsigned i=0;i<n;i++)q->data[(h+i)&127u]=data[i];
 atomic_store_explicit(&q->head,(h+n)&127u,memory_order_release);
 n12_reg_uart_txe(b,1);
 return 1;
}
typedef struct {
 N12Parser parser;
 N12Session session;
 N12Frame reply;
 uint8_t pending;
} N12Link;
/* Foreground only. Caller masks UART IRQ for the enqueue operation. */
static inline int n12_link_reply_locked(N12Link *l,N12Runtime *s,const N12Bus *b){
 if(!l->pending)return 0;
 uint8_t wire[N12_WIRE_MAX];
 unsigned n=n12_encode(&l->reply,wire);
 if(!n12_core_enqueue_frame_locked(s,b,wire,n))return 0;
 l->pending=0;n12_hello_commit(&l->session);return 1;
}
/* Bounded RX drain; retry pending reply before consuming another request. */
static inline unsigned n12_link_rx(N12Link *l,N12Runtime *s,unsigned budget){
 unsigned count=0;uint8_t c;N12Frame f;
 while(!l->pending&&count<budget&&N12ByteQueue_pop(&s->rx,&c)){
  count++;
  if(n12_parse(&l->parser,c,&f)==1&&
     n12_hello_prepare(&l->session,&f,atomic_load_explicit(&s->tick,memory_order_relaxed),&l->reply))
   l->pending=1;
 }
 return count;
}
#endif
