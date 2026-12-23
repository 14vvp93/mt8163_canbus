/* Standalone replay core; transport and runtime integration are separate. */
#include <stdint.h>
#include <stdbool.h>
#define REPLAY_MAX 128u
#define REPLAY_MS 30000u
typedef struct { uint16_t at,id; uint8_t len,data[8]; } replay_frame;
typedef struct {
 replay_frame frames[REPLAY_MAX];
 uint16_t count,index;
 uint32_t start,heartbeat;
 bool running;
} replay_state;
static bool replay_valid(const replay_frame *f)
{
 const uint8_t *d=f->data;
 if(f->at>=REPLAY_MS) return false;
 switch(f->id){
 case 0x28f:
  return f->len==8 && d[0]==0x80 && !d[1] && !d[2] && !d[3] && !d[5] && !d[6] &&
   (((d[4]==0x20 || d[4]==0xa0) && !d[7]) ||
    (d[4]==0x28 && d[7]==0x10) || (d[4]==0x30 && d[7]==8));
 case 0x290: return f->len==8 && d[0]==0xc0;
 case 0x291: return f->len==8 && d[0]==0x87 && !d[6] && !d[7];
 case 0x292: return f->len==8 && !d[0] && !d[1] && !d[2] && !d[3] && d[4]==0x20 && !d[5] && !d[6] && !d[7];
 case 0x50c: return f->len==3 && d[0]==0x11 && d[1]==2 && !d[2];
 default: return false;
 }
}
bool replay_add(replay_state *s,const replay_frame *f)
{
 if(s->running || s->count>=REPLAY_MAX || !replay_valid(f)) return false;
 if(s->count && f->at<=s->frames[s->count-1].at) return false;
 /* Per-ID rate bounds, including radio. */
 for(unsigned i=s->count;i>0;i--){
  const replay_frame *p=&s->frames[i-1];
  if(p->id==f->id){
   if((unsigned)(f->at-p->at)<(f->id==0x50c?500u:20u)) return false;
   break;
  }
 }
 s->frames[s->count++]=*f;
 return true;
}
bool replay_start(replay_state *s,uint32_t now)
{
 if(s->running || !s->count) return false;
 s->index=0; s->start=s->heartbeat=now; s->running=true;
 return true;
}
void replay_stop(replay_state *s){s->running=false;}
void replay_heartbeat(replay_state *s,uint32_t now){s->heartbeat=now;}
/* Caller owns mailbox, abort/release and normal scheduler restoration.
 * Only advance after confirmed TX; never catch up overdue frames. */
const replay_frame *replay_due(replay_state *s,uint32_t now)
{
 if(!s->running) return 0;
 if(now-s->heartbeat>=1000u || now-s->start>=REPLAY_MS || s->index>=s->count){
  replay_stop(s); return 0;
 }
 const replay_frame *f=&s->frames[s->index];
 uint32_t elapsed=now-s->start;
 if(elapsed<f->at) return 0;
 if(elapsed-f->at>20u){replay_stop(s);return 0;}
 return f;
}
void replay_ack(replay_state *s,bool ok)
{
 if(!s->running) return;
 if(!ok || ++s->index>=s->count) replay_stop(s);
}
#ifdef MTF_REPLAY_TEST
#include <assert.h>
#include "replay_wire.c"
int main(void)
{
 replay_state s={0};
 replay_wire w={0};
 uint16_t crc=rw_crc(rw_crc(0xffff,RW_CLEAR),0);
 uint8_t packet[]={0xa5,0x5a,RW_CLEAR,0,(uint8_t)crc,(uint8_t)(crc>>8)};
 for(unsigned i=0;i<sizeof(packet);i++) assert(rw_byte(&w,packet[i],i)==(i==sizeof(packet)-1));
 assert(rw_load(&s,&w));
 packet[5]^=1;
 for(unsigned i=0;i<sizeof(packet);i++) assert(!rw_byte(&w,packet[i],10+i));
 replay_frame f={.id=0x28f,.len=8,.data={0x80,0,0,0,0x28,0,0,0x10}};
 assert(replay_add(&s,&f));
 assert(!replay_add(&s,&f));
 f.at=100;f.data[4]=0x20;f.data[7]=0;
 assert(replay_add(&s,&f));
 f.id=0x401;f.at=200;assert(!replay_add(&s,&f));
 assert(replay_start(&s,1000));
 assert(replay_due(&s,1000)==&s.frames[0]);
 replay_ack(&s,true);
 assert(!replay_due(&s,1099));
 assert(replay_due(&s,1100)==&s.frames[1]);
 replay_ack(&s,true);assert(!s.running);
 assert(replay_start(&s,2000));
 assert(!replay_due(&s,2021) && !s.running);
 assert(replay_start(&s,3000));
 assert(!replay_due(&s,4000) && !s.running);
 return 0;
}
#endif
