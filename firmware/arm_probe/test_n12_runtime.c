#include <assert.h>
#include <stdio.h>
#include "n12_runtime.h"
typedef struct {uint32_t fifo,id,dlc,lo,hi,us,ud,ts,tx; unsigned releases,reads,writes; int tx_irq;} Mock;
static uint32_t rd(void *p,uintptr_t a){
 Mock *m=p;
 switch(a){
 case N12_CAN_BASE+0xc:return m->fifo;
 case N12_CAN_BASE+0x1b0:return m->id;
 case N12_CAN_BASE+0x1b4:return m->dlc;
 case N12_CAN_BASE+0x1b8:return m->lo;
 case N12_CAN_BASE+0x1bc:return m->hi;
 case N12_UART_BASE:return m->us;
 case N12_UART_BASE+4:m->reads++;return m->ud;
 case N12_TIM_BASE+0x10:return m->ts;
 default:assert(0);return 0;
 }
}
static void wr(void *p,uintptr_t a,uint32_t v){
 Mock *m=p;
 switch(a){
 case N12_CAN_BASE+0xc:
  if(v==16){assert(m->fifo&16u);m->fifo&=~16u;}
  else {assert(v==32&&(m->fifo&3u));m->releases++;m->fifo--;}
  break;
 case N12_UART_BASE+4:m->tx=v;m->writes++;break;
 case N12_TIM_BASE+0x10:assert(v==0xfffffffeu);m->ts&=v;break;
 default:assert(0);
 }
}
static void tx_irq(void *p,int enabled){((Mock*)p)->tx_irq=enabled;}
int main(void){
 N12Runtime s; n12_runtime_init(&s);Mock m={0};
 N12Bus b={&m,rd,wr};N12Sample v;uint8_t c;
 assert(!n12_can_step(&s,&b));
 for(unsigned round=0;round<1000;round++){
  for(unsigned i=0;i<16;i++){
   m.fifo=1;m.id=(0x200u+i)<<21;m.dlc=8;m.lo=i;m.hi=0;
   assert(n12_can_step(&s,&b));
  }
  for(unsigned i=0;i<15;i++){
   assert(N12CanQueue_pop(&s.can,&v));assert(v.bytes[11]==i);
  }
  assert(!N12CanQueue_pop(&s.can,&v));
  for(unsigned i=0;i<127;i++)assert(N12ByteQueue_push(&s.tx,(uint8_t)i));
  assert(!N12ByteQueue_push(&s.tx,0));
  m.us=0xa0;
  for(unsigned i=0;i<127;i++){m.ud=i;n12_uart_step(&s,&b);assert(m.tx==i);}
  for(unsigned i=0;i<127;i++){assert(N12ByteQueue_pop(&s.rx,&c));assert(c==i);}
  assert(!N12ByteQueue_pop(&s.rx,&c));
  m.ts=1;n12_timer_step(&s,&b);n12_timer_step(&s,&b);
 }
 assert(s.can_dropped==1000&&s.uart_dropped==0&&m.releases==16000);
 assert(atomic_load(&s.tick)==1000&&m.writes==127000);
 m.us=0x21;n12_uart_step(&s,&b);assert(!N12ByteQueue_pop(&s.rx,&c));
 m.us=0x20;
 for(unsigned i=0;i<128;i++)n12_uart_step(&s,&b);
 assert(s.uart_dropped==1);
 atomic_store(&s.tick,UINT32_MAX);m.ts=1;n12_timer_step(&s,&b);assert(atomic_load(&s.tick)==0);
 m.us=0x80;assert(n12_uart_enqueue_locked(&s,42,&m,tx_irq));assert(m.tx_irq);
 assert(n12_uart_enqueue_locked(&s,43,&m,tx_irq));
 n12_uart_irq_step(&s,&b,tx_irq);assert(m.tx_irq&&m.tx==42);
 n12_uart_irq_step(&s,&b,tx_irq);assert(!m.tx_irq&&m.tx==43);
 assert(n12_uart_enqueue_locked(&s,44,&m,tx_irq));assert(m.tx_irq);
 m.us=0;n12_uart_irq_step(&s,&b,tx_irq);assert(m.tx_irq);
 m.us=0x80;n12_uart_irq_step(&s,&b,tx_irq);assert(!m.tx_irq&&m.tx==44);
 /* Hardware loss is counted even with an empty FIFO; FULL alone is not loss. */
 unsigned dropped=atomic_load(&s.can_dropped);
 m.fifo=16;assert(!n12_can_step(&s,&b)&&s.can_dropped==dropped+1);
 assert(!n12_can_step(&s,&b)&&s.can_dropped==dropped+1);
 m.fifo=8|16|1;assert(n12_can_step(&s,&b)&&s.can_dropped==dropped+2);
 assert(N12CanQueue_pop(&s.can,&v)&&m.fifo==8);
 assert(!n12_can_step(&s,&b)&&s.can_dropped==dropped+2);
 m.us=0x80;assert(!n12_uart_idle_locked(&s,&b));
 m.us=0xc0;assert(n12_uart_idle_locked(&s,&b));
 assert(N12ByteQueue_push(&s.tx,45));assert(!n12_uart_idle_locked(&s,&b));
 n12_uart_step(&s,&b);m.us=0x80;assert(!n12_uart_idle_locked(&s,&b));
 m.us=0xc0;assert(n12_uart_idle_locked(&s,&b));
 /* Compare direct slot publication against the pure record adapter across
  * every standard ID, DLC nibble, and standard/extended/RTR flag pair. */
 for(unsigned id=0;id<2048;id++)for(unsigned dlc=0;dlc<16;dlc++)for(unsigned flags=0;flags<4;flags++){
  m.id=(id<<21)|(flags<<1);m.dlc=dlc|0x5a00u;m.lo=0x12345678;m.hi=0x90abcdef;m.fifo=1;
  uint8_t expected[20];int valid=n12_can_record(m.id,m.dlc,m.lo,m.hi,expected);
  assert(n12_can_step(&s,&b));
  const N12Sample *p=n12_can_peek(&s.can);
  assert(!!p==valid);
  if(p){
   for(unsigned j=0;j<20;j++)assert(p->bytes[j]==expected[j]);
   assert(p->tick==atomic_load(&s.tick));
   n12_can_consume(&s.can);
  }
 }
 /* A borrowed slot cannot be overwritten while producer fills the ring. */
 m.id=0x401u<<21;m.dlc=8;m.lo=0x12345678;m.fifo=1;
 assert(n12_can_step(&s,&b));
 const N12Sample *p=n12_can_peek(&s.can);assert(p&&p->bytes[11]==0x78);
 for(unsigned i=0;i<14;i++){m.lo=i;m.fifo=1;assert(n12_can_step(&s,&b));}
 dropped=atomic_load(&s.can_dropped);
 m.id|=4;m.fifo=1;assert(n12_can_step(&s,&b)&&s.can_dropped==dropped);
 m.id&=~4u;m.fifo=1;assert(n12_can_step(&s,&b)&&s.can_dropped==dropped+1);
 assert(p->bytes[11]==0x78);n12_can_consume(&s.can);
 for(unsigned i=0;i<14;i++)assert(N12CanQueue_pop(&s.can,&v)&&v.bytes[11]==i);
 assert(!n12_can_peek(&s.can));
 printf("1000 queue stress cycles passed; runtime RAM %zu bytes\n",sizeof s);
 return 0;
}
