#ifndef N12_STOCK_UART_H
#define N12_STOCK_UART_H
#include <stdint.h>
/* Offline stock TX framing model, not the native COBS protocol.
 * A conservative 64-byte complete-frame limit follows the observed TX
 * stack allocation. This is our safety policy, not a stock RX guarantee.
 */
enum { N12_STOCK_UART_MAX_DATA=60, N12_STOCK_UART_MAX_FRAME=64 };
static inline int n12_stock_uart_fc(uint8_t type){
 switch(type){
 case 0x11: case 0x12: case 0x32: case 0x40: case 0x7d:
 case 0x24: case 0x41: case 0x33: case 0x29: return 1;
 default: return 0;
 }
}
/* Mode 2 flag selects regular FD framing even for type 28.
 * Return complete wire length, or zero without modifying output.
 * Caller provides nonoverlapping payload and output.
 */
static inline unsigned n12_stock_uart_encode(uint8_t mode,uint8_t flag,uint8_t type,
 const uint8_t *data,unsigned n,uint8_t *out,unsigned capacity){
 if((mode!=1&&mode!=2)||n>N12_STOCK_UART_MAX_DATA||(!data&&n)||!out)return 0;
 unsigned special=mode==2&&!flag&&type==0x28;
 unsigned size=n+(special?2u:4u);
 if(capacity<size)return 0;
 unsigned pos=0,sum=0;
 if(special)out[pos++]=0xfd;
 else if(mode==1){
  out[pos++]=0x2e;out[pos++]=type;out[pos++]=(uint8_t)n;sum=type+n;
 }else{
  out[pos++]=(!flag&&n12_stock_uart_fc(type))?0xfc:0xfd;
  out[pos++]=(uint8_t)(n+3u);out[pos++]=type;sum=n+3u+type;
 }
 for(unsigned i=0;i<n;i++){out[pos++]=data[i];sum+=data[i];}
 out[pos++]=(uint8_t)(mode==1?~sum:sum);
 return pos;
}
/* Validate a complete candidate TX frame against explicitly selected
 * framing. Special FD/28 lacks a length/type field, so no auto-detection.
 * No streaming parser or handler invocation is implied.
 */
static inline int n12_stock_uart_validate(uint8_t mode,uint8_t flag,uint8_t type,
 const uint8_t *frame,unsigned size){
 if(!frame||(mode!=1&&mode!=2)||size>N12_STOCK_UART_MAX_FRAME)return 0;
 unsigned special=mode==2&&!flag&&type==0x28;
 unsigned overhead=special?2u:4u;
 if(size<overhead||size-overhead>N12_STOCK_UART_MAX_DATA)return 0;
 unsigned n=size-overhead;
 if(special){if(frame[0]!=0xfd)return 0;}
 else if(mode==1){if(frame[0]!=0x2e||frame[1]!=type||frame[2]!=n)return 0;}
 else if(frame[0]!=(!flag&&n12_stock_uart_fc(type)?0xfc:0xfd)||
         frame[1]!=n+3u||frame[2]!=type)return 0;
 unsigned sum=0;
 for(unsigned i=1;i<size-1;i++)sum+=frame[i];
 return frame[size-1]==(uint8_t)(mode==1?~sum:sum);
}
#endif
