#ifndef N12_INIT_H
#define N12_INIT_H
#include "n12_hal_plan.h"

/* Offline startup policy. Board callbacks must be bounded and keep the
 * physical CAN transmitter isolated until explicitly authorized elsewhere.
 * No concrete MMIO or pin configuration is provided here. */
typedef struct {
 void *ctx;
 int (*qualified)(void *);
 int (*isolate)(void *);
 int (*clocks_ready)(void *);
 void (*request_init)(void *,int);
 int (*init_ack)(void *);
 int (*configure_silent)(void *,uint32_t);
} N12InitOps;
typedef enum {N12_INIT_OK,N12_INIT_INVALID,N12_INIT_BOARD,
 N12_INIT_ISOLATION,N12_INIT_CLOCK,N12_INIT_ENTER,
 N12_INIT_CONFIG,N12_INIT_EXIT,N12_INIT_ACTIVATE} N12InitResult;

static inline int n12_wait_ack(const N12InitOps *o,int expected,unsigned budget){
 for(unsigned i=0;i<budget;i++)
  if(o->init_ack(o->ctx)==expected)return 1;
 return 0;
}
static inline N12InitResult n12_init_passive(const N12InitOps *o,unsigned budget){
 if(!o||!budget||!o->qualified||!o->isolate||!o->clocks_ready||
    !o->request_init||!o->init_ack||!o->configure_silent)return N12_INIT_INVALID;
 if(!o->qualified(o->ctx))return N12_INIT_BOARD;
 if(!o->isolate(o->ctx))return N12_INIT_ISOLATION;
 if(!o->clocks_ready(o->ctx))return N12_INIT_CLOCK;
 o->request_init(o->ctx,1);
 if(!n12_wait_ack(o,1,budget))return N12_INIT_ENTER;
 if(!o->configure_silent(o->ctx,n12_can_timing(1)))return N12_INIT_CONFIG;
 o->request_init(o->ctx,0);
 if(!n12_wait_ack(o,0,budget)){
  o->request_init(o->ctx,1);
  return N12_INIT_EXIT;
 }
 return N12_INIT_OK;
}
#endif
