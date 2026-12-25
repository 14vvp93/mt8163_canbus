/* No UART, Android or stock application dependencies.
 * Board supplies monotonic time and ADC4 conversion. */
#include "service.c"
#include "keys.c"
#include "can.c"
/* Raise old profile, FD 04 12 key sum. */
typedef struct { uint8_t q[8],head,count,pos,held; bool trip; uint32_t since; } mtf_swc;
static bool swc_push(mtf_swc *s,uint8_t key)
{
 if(s->count==8) return false;
 s->q[(s->head+s->count)%8]=key; ++s->count; return true;
}
static inline uint8_t swc_byte(mtf_swc *s)
{
 uint8_t k=s->q[s->head], frame[]={0xfd,4,0x12,k,(uint8_t)(0x16+k)};
 uint8_t v=frame[s->pos++];
 if(s->pos==5){s->pos=0;s->head=(s->head+1)%8;--s->count;}
 return v;
}
typedef struct {
 mtf_swc swc;
 mtf_service service;
 mtf_keys keys;
 can_tx tx;
 mtf_key_event events[2];
 unsigned head,count;
 uint32_t sample_due,now,radio_due;
 bool radio_pending;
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
   if(r->swc.held && !r->swc.trip && r->swc.held>=0x13) (void)swc_push(&r->swc,0);
   r->swc.held=0;
   r->keys=(mtf_keys){0};
   r->service.app.held=0;
   r->service.app.fired=false;
  }
 }
 /* Own the mailbox until radio TX completes; never interleave LCD groups. */
 if(r->radio_pending || (!r->tx.pending && !r->service.count &&
    (int32_t)(now-r->radio_due)>=0)) {
  static const uint8_t radio[3]={0x11,2,0};
  bool ok=runtime_tx(r,0x50c,radio,3);
  r->radio_pending=r->tx.pending;
  if(!r->radio_pending) r->radio_due=now+(ok?620u:20u);
  return;
 }
 while(r->count) {
  mtf_key_event *e=&r->events[r->head];
  mtf_swc *s=&r->swc;
  if(s->count>5) break;
  if(e->marker && !s->held) {
   s->held=e->raw; s->since=e->time;
   s->trip=e->raw<=0x13 && r->service.app.trip.active;
   if(!s->trip && e->raw>=0x13) swc_push(s,e->raw);
  }
  if(s->trip || e->raw==0x11 || e->raw==0x12) {
   if(!e->marker && !s->trip && e->time-s->since<(e->raw==0x11?1500u:700u)) {
    swc_push(s,e->raw); swc_push(s,0);
    r->service.app.held=0;
   } else if(!mtf_service_input(&r->service,e->raw,e->marker,e->time)) break;
  } else if(!e->marker && s->held) swc_push(s,0);
  if(!e->marker) s->held=0;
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
typedef struct { uint32_t status; unsigned sent,aborts; uint32_t id,data,len; } runtime_mock;
static bool test_adc(void *ctx,uint16_t *value)
{
 ++*(unsigned*)ctx; *value=4095; return true;
}
static uint32_t mock_read(void *ctx,unsigned off)
{
 return off==8?((runtime_mock*)ctx)->status:0;
}
static void mock_write(void *ctx,unsigned off,uint32_t value)
{
 runtime_mock *m=ctx;
 if(off==0x180) m->id=value>>21;
 if(off==0x184) m->len=value;
 if(off==0x188) m->data=value;
 if(off==8 && value==0x80) m->aborts++;
 if(off==0x180 && (value&1)) { m->sent++; m->status=0; }
}
int main(void)
{
 runtime_mock m={.status=1u<<26};
 can_io io={mock_read,mock_write,&m};
 mtf_runtime r={0}; r.tx.io=&io;
 unsigned samples=0;
 mtf_runtime blocked={0}; blocked.tx.io=&io;
 m.status=0;
 mtf_runtime_step(&blocked,0,test_adc,&samples);
 mtf_runtime_step(&blocked,10,test_adc,&samples);
 assert(samples==2);
 m.status=1u<<26;
 static const uint32_t expected[]={0x0211,0x0211,0x0211};
 for(unsigned i=0;i<3;i++){
  uint32_t now=i*621u;
  m.status=1u<<26;
  mtf_runtime_step(&r,now,0,0);
  assert(r.radio_pending && m.id==0x50c && m.len==3 && m.data==expected[i]);
  m.status=3;
  mtf_runtime_step(&r,now+1,0,0);
  assert(!r.radio_pending);
 }
 m.sent=0; m.status=1u<<26;
 mtf_runtime_step(&r,1244,0,0);
 assert(r.tx.pending && !r.tx.aborting && m.sent==1 && !m.aborts);
 m.status=3;
 mtf_runtime_step(&r,1245,0,0);
 assert(r.service.dis_phase==1 && !r.tx.pending);
 m.status=1u<<26;
 mtf_runtime_step(&r,1457,0,0);
 assert(r.tx.pending && !r.tx.aborting && m.sent==2 && !m.aborts);
 m.status=3;
 mtf_runtime_step(&r,1458,0,0);
 assert(r.service.dis_phase==2 && !r.tx.pending);
 return 0;
}
#endif
