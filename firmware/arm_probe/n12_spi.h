#ifndef N12_SPI_H
#define N12_SPI_H
#include "n12_lcd.h"
enum {N12_SPI_BYTES=15,N12_SPI_TXE=2,N12_SPI_RXNE=1,N12_SPI_EVENT_MS=50,N12_SPI_CYCLE_EVENTS=11};
/* Initial RAM 20000008..0A, not a guarantee of live values. */
static const uint8_t n12_spi_initial_aux[3]={0x0c,0x06,0x02};
typedef struct {uint8_t first,second,length,wire[N12_SPI_BYTES];} N12SpiPacket;
/* Stock selector 1d02. Selector 1 is handled by n12_spi_schedule with a qualified auxiliary buffer.
 * The caller supplies a qualified snapshot and the selector; no assumed cadence.
 */
static inline int n12_spi_packet(const N12LcdFrames *f,unsigned selector,int qualified,N12SpiPacket *p){
 if(!qualified||!f||!p||selector<2||selector>10)return 0;
 const uint8_t *src;
 unsigned type=(selector-2)%3;
 p->first=type==2?2:0;p->second=4;p->length=15;
 p->wire[0]=type==0?0x80:type==1?0x90:0;
 src=type==0?f->spi:type==1?f->indicators:f->segments;
 for(unsigned j=0;j<14;j++)p->wire[j+1]=src[j];
 return 1;
}
/* Stock 1cf8..1d6e: increment first, dispatch 1..10, reset at 11.
 * Caller qualifies the three bytes at RAM 20000008 independently.
 * Missing auxiliary bytes resets our model (deliberate fail-closed policy).
 */
typedef struct {uint8_t phase;} N12SpiSchedule;
static inline int n12_spi_schedule(N12SpiSchedule *s,const N12LcdFrames *f,const uint8_t aux[3],int qualified,N12SpiPacket *p){
 if(!s)return 0;
 if(!qualified||!f||!aux||!p||s->phase>=10){s->phase=0;return 0;}
 if(++s->phase!=1)return n12_spi_packet(f,s->phase,1,p);
 *p=(N12SpiPacket){.first=0,.second=3,.length=4,.wire={0x49,aux[0],aux[1],aux[2]}};
 return 1;
}
/* Stock 4f36..4f44 -> 1114: consumed 50-tick event, mode bit7
 * inhibits the call without changing its phase. Event coalescing is
 * external; never catch up by bursting missed packets.
 * Loss of qualification is a separate proposed reset policy.
 */
static inline int n12_spi_event(N12SpiSchedule *s,const N12LcdFrames *f,const uint8_t aux[3],int qualified,int event50,uint8_t mode,N12SpiPacket *p){
 if(!s)return 0;
 if(!qualified){s->phase=0;return 0;}
 if(!event50||(mode&0x80u))return 0;
 return n12_spi_schedule(s,f,aux,1,p);
}
static inline int n12_spi_packet_valid(const N12SpiPacket *p){
 return p&&((p->length==4&&p->first==0&&p->second==3&&p->wire[0]==0x49)||
 (p->length==15&&p->second==4&&((p->first==0&&(p->wire[0]==0x80||p->wire[0]==0x90))||(p->first==2&&p->wire[0]==0))));
}
typedef struct {
 void *ctx;
 uint32_t (*status)(void *);
 void (*write)(void *,uint8_t);
 uint8_t (*read)(void *);
} N12SpiBus;
typedef enum {N12_SPI_OK,N12_SPI_INVALID,N12_SPI_FAULT,N12_SPI_STALE_RX,N12_SPI_TX_TIMEOUT,N12_SPI_RX_TIMEOUT,N12_SPI_PHASE_FAILED} N12SpiResult;
typedef struct {uint8_t fault;} N12SpiState;
/* Poll budget per stage, NOT microseconds. Callbacks must themselves be bounded.
 * No register access here. A fault blocks further writes until the caller
 * has independently recovered/requalified the peripheral and reset this state.
 */
static inline N12SpiResult n12_spi_exchange(N12SpiState *s,const N12SpiBus *b,uint8_t value,unsigned budget){
 if(!s||!b||!b->status||!b->write||!b->read||!budget)return N12_SPI_INVALID;
 if(s->fault)return N12_SPI_FAULT;
 unsigned j;
 for(j=0;j<budget;j++){
  uint32_t flags=b->status(b->ctx);
  if(flags&N12_SPI_RXNE){s->fault=1;return N12_SPI_STALE_RX;}
  if(flags&N12_SPI_TXE)break;
 }
 if(j==budget){s->fault=1;return N12_SPI_TX_TIMEOUT;}
 b->write(b->ctx,value);
 for(j=0;j<budget;j++)if(b->status(b->ctx)&N12_SPI_RXNE){
  (void)b->read(b->ctx);return N12_SPI_OK;
 }
 s->fault=1;return N12_SPI_RX_TIMEOUT;
}
/* Logical phase boundary callbacks, NOT recovered GPIO levels or delays.
 * prepare handles first/second selectors, before/after handle command/data
 * framing. finish is mandatory after ANY prepare attempt, including failure.
 * A failed transfer is never retried automatically.
 */
typedef struct {
 void *ctx;
 int (*prepare)(void *,uint8_t,uint8_t);
 int (*before)(void *,unsigned);
 int (*after)(void *,unsigned);
 void (*finish)(void *,int);
} N12SpiPhases;
static inline N12SpiResult n12_spi_transfer(N12SpiState *s,const N12SpiBus *b,const N12SpiPhases *h,const N12SpiPacket *p,unsigned budget,int qualified){
 if(!qualified||!s||!b||!b->status||!b->write||!b->read||!h||!h->prepare||!h->before||!h->after||!h->finish||!p||!budget)return N12_SPI_INVALID;
 if(!n12_spi_packet_valid(p))return N12_SPI_INVALID;
 if(s->fault)return N12_SPI_FAULT;
 N12SpiResult result=N12_SPI_PHASE_FAILED;
 if(h->prepare(h->ctx,p->first,p->second)){
  result=N12_SPI_OK;
  for(unsigned j=0;j<p->length;j++){
   if(!h->before(h->ctx,j)){result=N12_SPI_PHASE_FAILED;break;}
   result=n12_spi_exchange(s,b,p->wire[j],budget);
   if(result!=N12_SPI_OK)break;
   if(!h->after(h->ctx,j)){result=N12_SPI_PHASE_FAILED;break;}
  }
 }
 if(result!=N12_SPI_OK)s->fault=1;
 h->finish(h->ctx,result==N12_SPI_OK);
 return result;
}
#endif
