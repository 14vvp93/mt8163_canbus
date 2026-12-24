/* Board callback must report actual successful TX, not mailbox acceptance.
 * One foreground owner; call repeatedly with monotonic milliseconds. */
#include "app.c"
typedef bool (*mtf_tx)(void *,uint16_t,const uint8_t *,uint8_t);
typedef struct {
 mtf_app app;
 uint32_t due, group_since;
 uint8_t index, count;
 uint16_t ids[4];
 uint8_t data[4][8];
 bool started;
 uint8_t dis_phase;
 bool dis_attempted;
 uint8_t info_stage;
 uint32_t dis_since;
} mtf_service;
static void mtf_group(mtf_service *s)
{
 uint8_t a[8],b[8],c[8];
 mtf_lcd(&s->app,a,b); mtf_payload(&s->app.trip,c);
 unsigned p=s->app.trip.selected;
 /* C0/85 overlap variants need the last seven characters. */
 if(p==1 || p==4) {
  char label[13]; mtf_label(&s->app.trip,label);
  b[0]=0x85; memcpy(b+1,label+5,7);
 }
 bool text_first=p==1 || p==2;
 s->ids[0]=text_first?0x290:0x28f;
 s->ids[1]=text_first?0x291:0x290;
 s->ids[2]=text_first?0x28f:0x291;
 memcpy(s->data[0],text_first?a:c,8);
 memcpy(s->data[1],text_first?b:a,8);
 memcpy(s->data[2],text_first?c:b,8);
 s->count=3;
 if(p==0 || p==6 || p==7) {
  s->ids[3]=0x292;
  memset(s->data[3],0,8); s->data[3][4]=0x20;
  s->count=4;
 }
 s->index=0;
}
/* Events must be delivered only between groups to preserve pulse accounting. */
bool mtf_service_input(mtf_service *s,uint8_t raw,uint8_t marker,uint32_t now)
{
 if(s->count) return false;
 uint8_t before=s->app.trip.remaining;
 mtf_input(&s->app,raw,marker,now);
 if(s->dis_phase==2 && !before && s->app.trip.remaining>1) s->due=now;
 if(s->dis_phase==2 && !s->info_stage && s->app.trip.selected==0 && s->app.trip.remaining==1 && !s->app.trip.clock && raw==0x13 && !marker) { s->info_stage=1; s->due=now; }
 return true;
}
void mtf_service_step(mtf_service *s,uint32_t now,mtf_tx tx,void *ctx)
{
 if(!tx) return;
 /* Cold-start experiment: two acknowledged neutral frames before LCD traffic. */
 if(s->dis_phase<2) {
  if(s->dis_phase && (int32_t)(now-s->due)<0) return;
  if(!s->dis_attempted) { s->dis_attempted=true; s->dis_since=now; }
  uint8_t d[8]={0x80,0,0,0,0x20,0,0,0};
  if(s->dis_phase) d[4]=0xa0;
  if(tx(ctx,0x28f,d,8)) { s->dis_phase++; s->due=now+212u; s->started=true; s->dis_attempted=false; }
  else if((uint32_t)(now-s->dis_since)>=80u) {
   /* Experimental startup must not block normal LCD service. */
   s->dis_phase=2; s->due=now+212u; s->started=true;
  }
  return;
 }
 if(!s->count) {
  uint8_t before=s->app.trip.remaining;
  mtf_app_tick(&s->app,now);
  if(!before && s->app.trip.remaining>1) s->due=now;
  if(s->started && (int32_t)(now-s->due)<0) return;
  s->started=true; s->due=now+mtf_period(&s->app.trip);
  mtf_group(s); s->group_since=now;
 }
 if(!tx(ctx,s->ids[s->index],s->data[s->index],8)) {
  if((uint32_t)(now-s->group_since)>=80u) {
   s->count=0; s->info_stage=0;
   /* Lost group: never credit an unconfirmed command or cancel menu.
    * End any outstanding pulse and retry neutral release before switching. */
   if(s->app.trip.remaining) {
    s->app.trip.remaining=0;
    s->app.trip.release=true;
   }
  }
  return;
 }
 if(++s->index==s->count) {
  s->count=0;
  if(s->info_stage==1 && s->app.trip.remaining) { s->info_stage=2; s->due=now+70u; return; }
  if(s->info_stage==2) { s->info_stage=0; s->due=now+30u; }
  mtf_sent(&s->app.trip);
 }
}
#ifdef MTF_SERVICE_TEST
#include <assert.h>
typedef struct { unsigned n; bool ready; uint16_t id[8]; } test_tx;
static bool send(void *ctx,uint16_t id,const uint8_t *data,uint8_t len)
{
 test_tx *t=ctx; assert(data && len==8);
 if(!t->ready) return false;
 t->id[t->n++]=id; return true;
}
int main(void)
{
 mtf_service startup={0}; test_tx t={0};
 t.ready=true;
 mtf_service_step(&startup,0,send,&t);
 assert(startup.dis_phase==1 && t.n==1);
 mtf_service_step(&startup,211,send,&t); assert(t.n==1);
 mtf_service_step(&startup,212,send,&t); assert(startup.dis_phase==2 && t.n==2);
 t.n=0; t.ready=false;
 mtf_service unavailable={0};
 mtf_service_step(&unavailable,0,send,&t);
 mtf_service_step(&unavailable,79,send,&t);
 assert(unavailable.dis_phase==0);
 mtf_service_step(&unavailable,80,send,&t);
 assert(unavailable.dis_phase==2 && !unavailable.count);
 mtf_service_step(&unavailable,292,send,&t);
 assert(unavailable.count==4);
 mtf_service s={.dis_phase=2};
 mtf_service_step(&s,0,send,&t);
 assert(s.count==4 && s.index==0);
 assert(!mtf_service_input(&s,0x16,1,0));
 t.ready=true;
 for(unsigned i=0;i<4;i++) mtf_service_step(&s,i,send,&t);
 assert(!s.count && t.n==4 && t.id[0]==0x28f && t.id[3]==0x292);
 mtf_service_step(&s,211,send,&t); assert(t.n==4);
 mtf_service_step(&s,212,send,&t); assert(t.n==5);
 mtf_service failed={.dis_phase=2}; t.ready=false;
 mtf_service_step(&failed,0,send,&t);
 mtf_service_step(&failed,80,send,&t);
 assert(!failed.count && !failed.app.trip.active);
 failed.app.trip.active=true; failed.app.trip.remaining=1;
 mtf_service_step(&failed,212,send,&t);
 mtf_service_step(&failed,292,send,&t);
 assert(!failed.count && failed.app.trip.active && !failed.app.trip.remaining && failed.app.trip.release);
 assert(mtf_service_input(&failed,0x16,1,81));
 mtf_service fast={.dis_phase=2,.started=true,.due=1100};
 fast.app.trip.active=true; fast.app.trip.last=0;
 t.n=0; t.ready=true;
 assert(mtf_service_input(&fast,0x13,1,0));
 mtf_service_step(&fast,999,send,&t); assert(!t.n);
 mtf_service_step(&fast,1000,send,&t);
 assert(t.n==1 && fast.app.trip.remaining==5 && fast.due==1212);
 return 0;
}
#endif
