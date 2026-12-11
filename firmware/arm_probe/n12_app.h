#ifndef N12_APP_H
#define N12_APP_H
#include "n12_telemetry.h"
typedef struct {
 N12Link link;
 N12Telemetry telemetry;
 N12Diagnostics diagnostics;
} N12App;
typedef struct {
 void *ctx;
 unsigned (*save)(void *);
 void (*restore)(void *,unsigned);
} N12Critical;
static inline void n12_app_init(N12App *a){*a=(N12App){0};}
/* Foreground only, after successful core startup.
 * Critical callbacks save/restore UART IRQ state, never blindly enable it.
 * CAN and timer ISRs may continue. No CAN transmission. */
static inline unsigned n12_app_step(N12App *a,N12Runtime *r,const N12Bus *b,const N12Critical *c){
 if(!a||!r||!b||!c||!c->save||!c->restore)return 0;
 unsigned work=n12_core_drain(r,&a->telemetry,n12_telemetry_observe,15);
 work+=n12_link_rx(&a->link,r,64);
 unsigned state=c->save(c->ctx);
 if(n12_link_reply_locked(&a->link,r,b)){
  n12_telemetry_resync(&a->telemetry);
  a->diagnostics.sent=0;
  work++;
 }
 uint32_t now=atomic_load_explicit(&r->tick,memory_order_relaxed);
 work+=n12_telemetry_send_locked(&a->telemetry,&a->link,r,b,now);
 work+=n12_diagnostics_send_locked(&a->diagnostics,&a->telemetry,&a->link,r,b,now);
 c->restore(c->ctx,state);
 return work;
}
#endif
