#ifndef N12_INFO_PULSE_H
#define N12_INFO_PULSE_H
#include <stdint.h>
/* Offline candidate delivery state. Acknowledgement means an authorized
 * model output, NOT physical CAN delivery. No command queue or retries. */
enum {N12_PULSE_IDLE,N12_PULSE_WAIT_HIGH,N12_PULSE_HIGH,N12_PULSE_WAIT_LOW,N12_PULSE_GAP};
/* Session counters wrap modulo 2^32. Completion means a low candidate
 * after a high candidate, never an acknowledgement from the vehicle. */
typedef struct {uint32_t accepted,completed,busy,canceled,expired;} N12PulseStats;
typedef struct {uint32_t since;uint8_t phase,long_hold;N12PulseStats stats;} N12InfoPulse;
enum {N12_PULSE_START_LIMIT=400,N12_PULSE_RELEASE_LIMIT=400,N12_PULSE_LONG_RELEASE_LIMIT=1800};
/* Candidate-only deadlines. WAIT_LOW retains the first high timestamp.
 * Timeout cannot guarantee delivery of a physical neutral frame. */
static inline int n12_pulse_overdue(const N12InfoPulse *p,uint32_t now){
 uint32_t age=now-p->since;
 return (p->phase==N12_PULSE_WAIT_HIGH&&age>=N12_PULSE_START_LIMIT)||
 ((p->phase==N12_PULSE_HIGH||p->phase==N12_PULSE_WAIT_LOW)&&age>=(p->long_hold?N12_PULSE_LONG_RELEASE_LIMIT:N12_PULSE_RELEASE_LIMIT));
}
static inline void n12_pulse_reset(N12InfoPulse *p){*p=(N12InfoPulse){0};}
static inline void n12_pulse_cancel(N12InfoPulse *p){
 if(p->phase==N12_PULSE_WAIT_HIGH||p->phase==N12_PULSE_HIGH||p->phase==N12_PULSE_WAIT_LOW)
  p->stats.canceled++;
 p->phase=N12_PULSE_IDLE;p->since=0;p->long_hold=0;
}
static inline void n12_pulse_expire(N12InfoPulse *p){
 if(p->phase==N12_PULSE_WAIT_HIGH||p->phase==N12_PULSE_HIGH||p->phase==N12_PULSE_WAIT_LOW){
  p->stats.expired++;p->phase=N12_PULSE_IDLE;p->since=0;p->long_hold=0;
 }
}
/* Long hold is a pure model option, not connected to gesture dispatch. */
static inline int n12_pulse_request_kind(N12InfoPulse *p,uint32_t now,int long_hold){
 if(p->phase!=N12_PULSE_IDLE){p->stats.busy++;return 0;}
 p->stats.accepted++;
 p->phase=N12_PULSE_WAIT_HIGH;p->since=now;p->long_hold=long_hold!=0;return 1;
}
static inline int n12_pulse_request(N12InfoPulse *p,uint32_t now){return n12_pulse_request_kind(p,now,0);}
static inline int n12_pulse_level(N12InfoPulse *p,uint32_t now){
 uint32_t age=now-p->since;
 if(p->phase==N12_PULSE_HIGH&&age>=(p->long_hold?1500u:200u))p->phase=N12_PULSE_WAIT_LOW;
 if(p->phase==N12_PULSE_GAP&&age>=100u)n12_pulse_cancel(p);
 return p->phase==N12_PULSE_WAIT_HIGH||p->phase==N12_PULSE_HIGH;
}
static inline void n12_pulse_ack(N12InfoPulse *p,uint32_t now,int high){
 if(p->phase==N12_PULSE_WAIT_HIGH&&high){p->phase=N12_PULSE_HIGH;p->since=now;}
 if(p->phase==N12_PULSE_WAIT_LOW&&!high){p->stats.completed++;p->phase=N12_PULSE_GAP;p->since=now;}
}
#endif
