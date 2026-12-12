#ifndef N12_KEY_POLICY_H
#define N12_KEY_POLICY_H
#include <stdint.h>
/* Proposed policy, not stock behavior. Source selection is explicit at init.
 * One UART key level; independent MODE INFO route locked until release.
 * Caller owns source freshness, ordering, qualification and delivery. */
enum {N12_KEY_SRC_CAN=0,N12_KEY_SRC_ADC4=1,N12_KEY_SRC_ADC10=2};
typedef struct {uint8_t count,raw[2];} N12KeyChanges;
typedef struct {
 uint8_t enabled,held[3],active,gate,mode_route,info;
} N12KeyPolicy;
static inline void n12_key_policy_init(N12KeyPolicy *s,uint8_t sources){
 *s=(N12KeyPolicy){0};s->enabled=sources&7u;
}
static inline int n12_key_policy_valid(unsigned source,uint8_t raw){
 if(source>2)return 0;
 if(!raw)return 1;
 return source==N12_KEY_SRC_ADC4?(raw>=0x11&&raw<=0x16):
  raw==0x30||raw==0x31||raw==8;
}
/* Gate changes never manufacture a new press. A routed MODE is blocked
 * after gate closure until physical release, even if the gate reopens. */
static inline void n12_key_policy_gate(N12KeyPolicy *s,int gate){
 s->gate=gate!=0;
 if(!s->gate&&s->mode_route==1){s->mode_route=2;s->info=0;}
}
static inline uint8_t n12_key_policy_uart(const N12KeyPolicy *s,unsigned source){
 return source==N12_KEY_SRC_ADC4&&s->mode_route?0:s->held[source];
}
static inline N12KeyChanges n12_key_policy_reconcile(N12KeyPolicy *s){
 N12KeyChanges out={0};uint8_t next=0;
 for(unsigned i=0;i<3;i++){
  uint8_t raw=n12_key_policy_uart(s,i);
  if(raw&&raw==s->active)return out;
  if(raw&&!next)next=raw;
 }
 if(s->active)out.raw[out.count++]=0;
 if(next)out.raw[out.count++]=next;
 s->active=next;return out;
}
/* raw is a source-local level, zero = release. Marker repeats are not
 * forwarded: this policy is only for a host that consumes key levels. */
static inline N12KeyChanges n12_key_policy_set(N12KeyPolicy *s,unsigned source,uint8_t raw){
 if(!s||!n12_key_policy_valid(source,raw)||!(s->enabled&(1u<<source)))
  return (N12KeyChanges){0};
 if(source==N12_KEY_SRC_ADC4&&s->held[source]!=raw){
  s->mode_route=raw==0x11&&s->gate?1:0;
  s->info=s->mode_route==1;
 }
 s->held[source]=raw;
 return n12_key_policy_reconcile(s);
}
/* Source loss is an explicit release; global loss cancels all held levels
 * and gate. Call init again before changing the allowed-source mask. */
static inline N12KeyChanges n12_key_policy_loss(N12KeyPolicy *s){
 N12KeyChanges out={0};
 if(s->active)out.count=1;
 uint8_t enabled=s->enabled;n12_key_policy_init(s,enabled);
 return out;
}
#endif
