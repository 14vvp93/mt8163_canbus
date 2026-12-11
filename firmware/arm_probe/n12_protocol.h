#ifndef N12_PROTOCOL_H
#define N12_PROTOCOL_H
#include <stdint.h>
enum {N12_PAYLOAD_MAX=48,N12_RAW_MAX=55,N12_WIRE_MAX=57};
typedef struct {uint8_t type,len,data[48];uint16_t seq;} N12Frame;
static inline uint16_t n12_crc(const uint8_t *p,unsigned n){
 uint16_t crc=0xffff;
 while(n--){crc^=(uint16_t)*p++<<8;for(unsigned i=0;i<8;i++)crc=(uint16_t)((crc<<1)^((crc&0x8000)?0x1021:0));}
 return crc;
}
static inline unsigned n12_encode(const N12Frame *f,uint8_t out[N12_WIRE_MAX]){
 if(f->len>N12_PAYLOAD_MAX)return 0;
 uint8_t raw[N12_RAW_MAX]={1,f->type,(uint8_t)f->seq,(uint8_t)(f->seq>>8),f->len};
 for(unsigned i=0;i<f->len;i++)raw[5+i]=f->data[i];
 unsigned n=5+f->len;uint16_t crc=n12_crc(raw,n);
 raw[n++]=(uint8_t)crc;raw[n++]=(uint8_t)(crc>>8);
 unsigned code=0,w=1;
 for(unsigned i=0;i<n;i++){
  if(raw[i])out[w++]=raw[i];
  else{out[code]=(uint8_t)(w-code);code=w++;}
 }
 out[code]=(uint8_t)(w-code);out[w++]=0;return w;
}
typedef struct {uint8_t buf[56],len,discard;} N12Parser;
/* Return 1 valid frame, 0 incomplete, -1 rejected frame. */
static inline int n12_parse(N12Parser *p,uint8_t c,N12Frame *f){
 if(c){
  if(p->discard)return 0;
  if(p->len==sizeof p->buf){p->discard=1;return 0;}
  p->buf[p->len++]=c;return 0;
 }
 unsigned n=p->len;p->len=0;
 if(p->discard){p->discard=0;return -1;}
 if(!n)return 0;
 uint8_t raw[N12_RAW_MAX];unsigned r=0,w=0;
 while(r<n){
  unsigned code=p->buf[r++];
  if(!code||code-1>n-r||code-1>sizeof raw-w)return -1;
  for(unsigned i=1;i<code;i++)raw[w++]=p->buf[r++];
  if(code!=255&&r<n){if(w==sizeof raw)return -1;raw[w++]=0;}
 }
 if(w<7||raw[0]!=1||raw[4]>48||w!=7u+raw[4])return -1;
 if(n12_crc(raw,w-2)!=(uint16_t)(raw[w-2]|((uint16_t)raw[w-1]<<8)))return -1;
 f->type=raw[1];f->seq=(uint16_t)(raw[2]|((uint16_t)raw[3]<<8));f->len=raw[4];
 for(unsigned i=0;i<f->len;i++)f->data[i]=raw[5+i];
 return 1;
}
enum {N12_HELLO=1,N12_HELLO_REPLY=2,N12_TELEMETRY=0x10,N12_DIAGNOSTICS=0x11};
enum {N12_CAP_PASSIVE_CAN=1,N12_CAP_DIAGNOSTICS=2};
typedef struct {uint16_t next_seq;uint8_t ready;} N12Session;
static inline void n12_put32(uint8_t *p,uint32_t v){
 for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));
}
/* Foreground session. A new valid HELLO suspends telemetry until reply queued. */
static inline int n12_hello_prepare(N12Session *s,const N12Frame *request,uint32_t tick,N12Frame *reply){
 if(request->type!=N12_HELLO||request->len)return 0;
 s->ready=0;
 *reply=(N12Frame){.type=N12_HELLO_REPLY,.len=8,.seq=s->next_seq};
 n12_put32(reply->data,N12_CAP_PASSIVE_CAN|N12_CAP_DIAGNOSTICS);
 n12_put32(reply->data+4,tick);
 return 1;
}
/* Call only after successful atomic reply enqueue. */
static inline void n12_hello_commit(N12Session *s){
 s->next_seq++;s->ready=1;
}
#endif
