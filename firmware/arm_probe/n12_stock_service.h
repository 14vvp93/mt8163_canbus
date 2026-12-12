#ifndef N12_STOCK_SERVICE_H
#define N12_STOCK_SERVICE_H
#include "n12_stock_state.h"
#include "n12_stock_uart.h"
/* Event-driven offline service: no hardware IO or inferred timer cadence.
 * Explicit events follow dispatcher order 4F56,4F68,4F8C.
 * Output batches are caller-owned; no queue delivery guarantee.
 */
typedef struct {uint8_t type,length,data[10];} N12StockMessage;
typedef struct {N12StockMessage messages[7];uint8_t count,can3f0;} N12StockBatch;
typedef struct {
 N12StockState state;
 uint8_t previous31[6],previous40[8],previous41[10],record29[2],previous29[2];
 uint8_t gate2,gate16,periodic_count,refresh_count,uart_mode,uart_flag;
} N12StockService;
enum {N12_STOCK_EVENT_CHANGE=1,N12_STOCK_EVENT_29=2,N12_STOCK_EVENT_REFRESH=4};
static inline void n12_stock_service_init(N12StockService *s){
 *s=(N12StockService){0};
 s->uart_mode=2;
 /* Initialized RAM before application startup; not a post-init snapshot. */
}
static inline void n12_stock_message(N12StockBatch *b,uint8_t type,const uint8_t *p,unsigned n){
 if(b->count>=7||n>10)return;
 N12StockMessage *m=&b->messages[b->count++];
 m->type=type;m->length=(uint8_t)n;
 for(unsigned i=0;i<n;i++)m->data[i]=p[i];
}
static inline int n12_stock_changed(uint8_t *old,const uint8_t *p,unsigned n){
 unsigned changed=0;
 for(unsigned i=0;i<n;i++){changed|=old[i]!=p[i];old[i]=p[i];}
 return changed!=0;
}
static inline unsigned n12_stock_service_rx(N12StockService *s,uint16_t id,const uint8_t *d,unsigned n,N12StockBatch *b){
 if(!s||!b)return 0;
 b->count=0;b->can3f0=0;
 unsigned flags=n12_stock_observe(&s->state,id,d,n);
 if(flags&N12_STOCK_UART33)n12_stock_message(b,0x33,s->state.records445.uart33,6);
 if(flags&N12_STOCK_UART32)n12_stock_message(b,0x32,s->state.records445.uart32,6);
 if(flags&N12_STOCK_KEY_CHANGE)n12_stock_message(b,0x12,&s->state.key470,1);
 return flags;
}
static inline void n12_stock_service_event(N12StockService *s,unsigned events,N12StockBatch *b){
 if(!s||!b)return;
 b->count=0;b->can3f0=0;
 if(s->state.mode_ec&128u)return;
 if(events&N12_STOCK_EVENT_CHANGE){
  s->state.uart31[5]=n12_stock_mask(s->state.uart31[5],128u,(s->gate16&1u)<<7);
  if(n12_stock_changed(s->previous31,s->state.uart31,6))n12_stock_message(b,0x31,s->state.uart31,6);
  if(n12_stock_changed(s->previous40,s->state.uart40,8))n12_stock_message(b,0x40,s->state.uart40,8);
  if(s->gate2&&n12_stock_changed(s->previous41,s->state.fields,10))n12_stock_message(b,0x41,s->state.fields,10);
 }
 if((events&N12_STOCK_EVENT_29)&&n12_stock_changed(s->previous29,s->record29,2))
  n12_stock_message(b,0x29,s->record29,2);
 if(events&N12_STOCK_EVENT_REFRESH){
  if(!s->gate16&&s->state.seen433&&!s->state.seen3f3&&s->periodic_count<20){
   s->periodic_count++;
   if(!(s->periodic_count&1u))b->can3f0=1;
  }
  if(++s->refresh_count>5){
   s->refresh_count=0;
   n12_stock_message(b,0x40,s->state.uart40,8);
   if(s->gate2){
    n12_stock_message(b,0x32,s->state.records445.uart32,6);
    n12_stock_message(b,0x33,s->state.records445.uart33,6);
   }
  }
 }
}
static inline unsigned n12_stock_service_encode(const N12StockService *s,const N12StockMessage *m,uint8_t *out,unsigned cap){
 if(!s||!m||m->length>10)return 0;
 return n12_stock_uart_encode(s->uart_mode,s->uart_flag,m->type,m->data,m->length,out,cap);
}
#endif
