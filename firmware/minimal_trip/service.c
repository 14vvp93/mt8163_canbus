#include "../trip/trip.c"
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
 assert(unavailable.count==3);
 mtf_service s={.dis_phase=2};
 mtf_service_step(&s,0,send,&t);
 assert(s.count==3 && s.index==0);
 assert(!mtf_service_input(&s,0x16,1,0));
 t.ready=true;
 for(unsigned i=0;i<3;i++) mtf_service_step(&s,i,send,&t);
 assert(!s.count && t.n==3 && t.id[0]==0x28f && t.id[2]==0x291);
 mtf_service_step(&s,211,send,&t); assert(t.n==3);
 mtf_service_step(&s,212,send,&t); assert(t.n==4);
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
 mtf_service_step(&fast,699,send,&t); assert(!t.n);
 mtf_service_step(&fast,700,send,&t);
 assert(t.n==1 && fast.app.trip.remaining==10 && fast.due==912);
 return 0;
}
#endif
