/* Pure application state; input events and successful TX ticks supplied by board layer. */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
enum { MTF_PERIOD=212, MTF_LONG_GROUPS=(2000+MTF_PERIOD-1)/MTF_PERIOD };
typedef enum { MODE_LONG, MODE_SHORT, NEXT, NEXT_LONG, PREV_SHORT, PREV_LONG } key;
typedef struct {
 uint8_t remaining;
 bool active, release, clock;
 uint32_t last;
} trip_state;
/* Zero initialized state. Events are debounced and emitted once per hold.
 */
void mtf_key(trip_state *s,key k,uint32_t now)
{
 if(k==MODE_SHORT) {
  s->active=false;
  if(s->remaining) { s->remaining=0; s->release=true; }
  return;
 }
 if(s->release || s->remaining) return;
 if(k==PREV_SHORT || k==PREV_LONG) {
  s->clock=true;
  s->remaining=k==PREV_SHORT?1:MTF_LONG_GROUPS;
  s->last=now; return;
 }
 if(k==MODE_LONG) s->active=true;
 if(!s->active) return;
 s->last=now;
 if(k==NEXT) s->remaining=1;
 if(k==NEXT_LONG) s->remaining=MTF_LONG_GROUPS;
}
void mtf_timeout(trip_state *s,uint32_t now)
{
 if(s->active && (uint32_t)(now-s->last)>=10000u) mtf_key(s,MODE_SHORT,now);
}
void mtf_label(const trip_state *s,char out[13])
{
 memcpy(out,"SIMPLESOFT 0",13);
 out[11]=s->active?'1':'0';
}
void mtf_payload(const trip_state *s,uint8_t out[8])
{
 memset(out,0,8);
 out[0]=0x80;
 out[4]=s->remaining?(s->clock?0x30:0x28):s->release?(s->clock?(s->active?0x20:0xa0):0x20):(s->active)?0x20:0xa0;
 out[7]=s->remaining?(s->clock?0x08:0x10):0;
}
/* Advance only after successful transmission of the generated payload. */
void mtf_sent(trip_state *s)
{
 if(s->remaining) {
  if(--s->remaining==0) s->release=true;
 } else if(s->release) { s->release=false; s->clock=false; }

}
#ifdef MTF_PROFILE_TEST
#include <assert.h>
int main(void) {
 trip_state s={0}; char label[13]; uint8_t d[8];
 mtf_payload(&s,d); assert(d[4]==0xa0 && d[7]==0);
 mtf_key(&s,MODE_LONG,0); mtf_label(&s,label); assert(!strcmp(label,"SIMPLESOFT 1"));
 mtf_key(&s,NEXT,1); mtf_payload(&s,d); assert(d[4]==0x28 && d[7]==0x10);
 mtf_sent(&s); mtf_payload(&s,d); assert(d[4]==0x20); mtf_sent(&s);
 mtf_key(&s,NEXT_LONG,2); assert(s.remaining==10);
 for(unsigned i=0;i<10;i++) { mtf_payload(&s,d); assert(d[4]==0x28 && d[7]==0x10); mtf_sent(&s); }
 assert(s.release); mtf_sent(&s);
 mtf_timeout(&s,10002); assert(!s.active);
 mtf_key(&s,PREV_LONG,10003); assert(s.remaining==10);
 for(unsigned i=0;i<10;i++) { mtf_payload(&s,d); assert(d[4]==0x30 && d[7]==8); mtf_sent(&s); }
 mtf_payload(&s,d); assert(d[4]==0xa0); mtf_sent(&s); assert(!s.clock);
 return 0;
}
#endif
