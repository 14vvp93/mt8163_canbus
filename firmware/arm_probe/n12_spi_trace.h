#ifndef N12_SPI_TRACE_H
#define N12_SPI_TRACE_H
#include "n12_spi.h"
/* Recovered logical calls, NOT physical GPIO levels. Delay arguments are
 * raw counts. Trace is offline, with no bus or GPIO callbacks.
 */
typedef enum {N12_TRACE_187C,N12_TRACE_3D16,N12_TRACE_DELAY,N12_TRACE_BYTE} N12TraceKind;
typedef struct {uint8_t kind,value;} N12TraceEvent;
enum {N12_TRACE_MAX=84};
static inline unsigned n12_spi_trace(const N12SpiPacket *p,N12TraceEvent out[N12_TRACE_MAX]){
 if(!out||!n12_spi_packet_valid(p))return 0;
 unsigned n=0;
 #define N12_TRACE(k,v) (out[n++]=(N12TraceEvent){k,v})
 N12_TRACE(N12_TRACE_187C,0x40);
 N12_TRACE(p->first==2?N12_TRACE_3D16:N12_TRACE_187C,0x10);
 N12_TRACE(N12_TRACE_187C,4);
 N12_TRACE(N12_TRACE_DELAY,20);
 N12_TRACE(N12_TRACE_BYTE,p->wire[0]);
 N12_TRACE(N12_TRACE_DELAY,40);
 N12_TRACE(N12_TRACE_3D16,0x40);
 N12_TRACE(N12_TRACE_DELAY,40);
 N12_TRACE(N12_TRACE_187C,0x10);
 N12_TRACE(p->second==4?N12_TRACE_3D16:N12_TRACE_187C,4);
 for(unsigned j=1;j<p->length;j++){
  N12_TRACE(N12_TRACE_187C,0x40);
  N12_TRACE(N12_TRACE_BYTE,p->wire[j]);
  N12_TRACE(N12_TRACE_DELAY,20);
  N12_TRACE(N12_TRACE_3D16,0x40);
  N12_TRACE(N12_TRACE_DELAY,40);
 }
 N12_TRACE(N12_TRACE_DELAY,60);
 N12_TRACE(N12_TRACE_3D16,0x10);
 N12_TRACE(N12_TRACE_3D16,4);
 N12_TRACE(N12_TRACE_3D16,0x40);
 #undef N12_TRACE
 return n;
}
#endif
