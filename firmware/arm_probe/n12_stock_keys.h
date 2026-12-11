#ifndef N12_STOCK_KEYS_H
#define N12_STOCK_KEYS_H
#include <stdint.h>
/* Stock 29f4..2a1a: only voice/telephone-related raw codes.
 * DLC >= 7 is the minimum safe access, not a measured vehicle DLC.
 */
static inline int n12_key470(const uint8_t *data,unsigned dlc,uint8_t *raw){
 if(!data||!raw||dlc<7||dlc>8)return 0;
 static const uint8_t keys[]={0,0x30,0x31,8};
 *raw=keys[(data[6]>>1)&3u];return 1;
}
/* Stock 47b4..4818, isolated model; no confirmed active caller.
 * marker is opaque: zero normalizes both input bytes to zero.
 * gate and inhibit correspond to RAM 200003CF/D0.
 * Caller supplies previous state and 28F data[4], never sends from here.
 */
typedef struct {uint8_t raw,marker;} N12StockKey;
typedef enum {N12_KEY_UNCHANGED,N12_KEY_UART,N12_KEY_INFO} N12KeyRoute;
static inline N12KeyRoute n12_stock_key_route(N12StockKey *prev,uint8_t raw,uint8_t marker,uint8_t gate,uint8_t inhibit,uint8_t *control){
 if(!marker)raw=0;
 if(raw==prev->raw&&marker==prev->marker)return N12_KEY_UNCHANGED;
 N12KeyRoute route=N12_KEY_UART;
 if(gate&&!inhibit){
  if(raw==0x11){*control|=8u;route=N12_KEY_INFO;}
  else if(raw==0&&prev->raw==0x11){*control&=(uint8_t)~8u;route=N12_KEY_INFO;}
 }
 prev->raw=raw;prev->marker=marker;
 return route;
}
#endif
