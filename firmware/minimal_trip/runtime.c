/* No UART, Android or stock application dependencies.
 * Board supplies monotonic time and ADC4 conversion. */
#include "service.c"
#include "keys.c"
#include "can.c"
typedef struct {
 mtf_service service;
 mtf_keys keys;
 can_tx tx;
 mtf_key_event events[2];
 unsigned head,count;
 uint32_t sample_due,now;
} mtf_runtime;
typedef bool (*mtf_adc_read)(void *,uint16_t *);
static bool runtime_tx(void *ctx,uint16_t id,const uint8_t *data,uint8_t len)
{
 mtf_runtime *r=ctx;
 return mtf_can_send(&r->tx,id,data,len,r->now);
}
void mtf_runtime_step(mtf_runtime *r,uint32_t now,mtf_adc_read adc,void *ctx)
{
 r->now=now;
 if(!r->count && adc && (int32_t)(now-r->sample_due)>=0) {
  uint16_t value;
  r->sample_due=now+10;
  if(adc(ctx,&value)) {
   r->head=0;
   r->count=mtf_keys_sample(&r->keys,value,now,r->events);
  } else {
   /* Invalid read is not a release gesture; discard stale held input. */
   r->keys=(mtf_keys){0};
   r->service.app.held=0;
   r->service.app.fired=false;
  }
 }
 while(r->count) {
  mtf_key_event *e=&r->events[r->head];
  if(!mtf_service_input(&r->service,e->raw,e->marker,e->time)) break;
  ++r->head; --r->count;
 }
 mtf_service_step(&r->service,now,runtime_tx,r);
 /* A discarded group must never credit its mailbox to the next group. */
 if(r->service.dis_phase>=2 && !r->service.count && r->tx.pending && !r->tx.aborting) {
  r->tx.io->write(r->tx.io->ctx,8,0x80u);
  r->tx.aborting=true;
 }
}

#ifdef MTF_RUNTIME_TEST
#include <assert.h>
typedef struct { uint32_t status; unsigned sent,aborts; } runtime_mock;
static uint32_t mock_read(void *ctx,unsigned off)
{
 return off==8?((runtime_mock*)ctx)->status:0;
}
static void mock_write(void *ctx,unsigned off,uint32_t value)
{
 runtime_mock *m=ctx;
 if(off==8 && value==0x80) m->aborts++;
 if(off==0x180 && (value&1)) { m->sent++; m->status=0; }
}
int main(void)
{
 runtime_mock m={.status=1u<<26};
 can_io io={mock_read,mock_write,&m};
 mtf_runtime r={0}; r.tx.io=&io;
 mtf_runtime_step(&r,0,0,0);
 assert(r.tx.pending && !r.tx.aborting && m.sent==1 && !m.aborts);
 m.status=3;
 mtf_runtime_step(&r,1,0,0);
 assert(r.service.dis_phase==1 && !r.tx.pending);
 m.status=1u<<26;
 mtf_runtime_step(&r,213,0,0);
 assert(r.tx.pending && !r.tx.aborting && m.sent==2 && !m.aborts);
 m.status=3;
 mtf_runtime_step(&r,214,0,0);
 assert(r.service.dis_phase==2 && !r.tx.pending);
 return 0;
}
#endif
