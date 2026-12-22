#ifndef V0113_INFO_SERVICE_H
#define V0113_INFO_SERVICE_H
#include "v0113_key_tx.h"
/* Captured SimpleSoft INFO waveform; bounded foreground owner. */
enum {N12_INFO_PERIOD=200,N12_INFO_SHORT=100,N12_INFO_LONG=2000,N12_INFO_RETRY=20,N12_INFO_DEADLINE=500};
typedef struct {
 uint32_t due,attempt,high_since;
 uint8_t running,owner,ready,high,remaining,pending,closing;
} N12InfoService;
/* PJCAN clock format flags are complementary. Use the qualified stock
 * 12-hour indication if present; otherwise default to 24-hour (03). */
static inline uint8_t n12_info_clock(uint8_t d7){return (d7&6u)==4u?5u:3u;}
static inline void n12_info_stop(N12InfoService *s){*s=(N12InfoService){0};}
static inline void n12_info_request(N12InfoService *s,uint8_t action){
 if(action==N12_G_EXIT){s->pending=0;if(!s->high)n12_info_stop(s);return;}
 if(!s->pending && !s->closing){
  if(action==N12_G_NEXT)s->pending=1;
  if(action==N12_G_RESET)s->pending=4;
  if(action==N12_G_PREV)s->pending=2;
  if(action==N12_G_CLOCK_LONG)s->pending=5;
 }
}
/* Return zero on qualification/queue deadline failure. Owner becomes true
 * only after first successful neutral enqueue; then suppress just stock 28F.
 * Each accepted frame sets the next due time (no burst/catch-up). */
static inline int n12_info_service(N12InfoService *s,int mode,uint32_t now,const uint8_t *record,N12CanEnqueue enqueue){
 if(!mode && !s->owner && !s->high){n12_info_stop(s);return 1;}
 if(!n12_info_record(record,20)||!enqueue){n12_info_stop(s);return 0;}
 if(!mode){
  s->pending=0;
  if(!s->closing){
   s->closing=1;s->remaining=0;s->due=now;s->attempt=now-N12_INFO_RETRY;
  }
 }else if(!s->running){
  s->running=1;s->due=now;s->attempt=now-N12_INFO_RETRY;
 }
 if((int32_t)(now-s->due)<0)return 1;
 /* Force release on prolonged queue congestion, independently of cadence. */
 if(s->high && s->remaining && ((uint32_t)(now-s->high_since)>=2500u ||
     (uint32_t)(now-s->due)>=N12_INFO_DEADLINE)){
  s->remaining=s->pending=0;s->due=now;
 }
 if((uint32_t)(now-s->due)>=N12_INFO_DEADLINE){
  /* A delayed foreground iteration deserves one release attempt if no
   * attempt was made for this release phase yet. */
  if(s->high && (int32_t)(s->attempt-s->due)<0)s->due=now;
  else {n12_info_stop(s);return 0;}
 }
 if((uint32_t)(now-s->attempt)<N12_INFO_RETRY)return 1;
 if(s->ready && !s->high && !s->remaining && s->pending){
  s->remaining=s->pending;s->pending=0;s->ready=0;
 }
 /* Captured menu neutral and INFO payload. */
 uint8_t press=s->remaining && (!s->high || (uint32_t)(now-s->high_since)<
     (s->remaining<4?N12_INFO_SHORT:N12_INFO_LONG));
 uint8_t clock=s->remaining==2 || s->remaining==5;
 uint8_t d4=press?(clock?0x30:0x28):(mode?0x20:0xa0);
 uint8_t copy[20];
 for(unsigned i=0;i<11;i++)copy[i]=record[i];
 for(unsigned i=11;i<19;i++)copy[i]=0;
 copy[11]=0x80;copy[15]=d4;copy[18]=press?(clock?0x08:0x10):0;copy[19]=record[19];
 s->attempt=now;
 if(enqueue(copy)!=1)return 1;
 s->owner=1;s->due=now+N12_INFO_PERIOD;
 if(press){
  if(!s->high)s->high_since=now;
  s->high=1;
 }else if(s->high){
  s->high=0;s->remaining=0;s->ready=0;
  if(s->closing)n12_info_stop(s);
 }else if(s->closing)n12_info_stop(s);
 else s->ready=1;
 return 1;
}
#endif
