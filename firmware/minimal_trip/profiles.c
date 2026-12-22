/* Pure application state; input events and successful TX ticks supplied by board layer. */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
typedef struct {
 char name[11];
 uint16_t period;
 uint8_t idle, high, release, d0high, d7high;
} profile;
static const profile profiles[] = {
 {"SIMPLESOFT",212,0x20,0x28,0x20,0x80,0x10},
 {"MANYA",250,0x20,0xa8,0xa0,0x80,0},
 {"AVR",251,0xa0,0xa8,0xa0,0xa0,0},
 {"NROACH",100,0x20,0x28,0x20,0x80,0},
 {"STM32",102,0x20,0x28,0x20,0x80,0},
 {"PJCAN",100,0x20,0xa8,0x20,0x80,0},
 {"SS FAST",100,0x20,0x28,0x20,0x80,0x10},
 {"SS SLOW",250,0x20,0x28,0x20,0x80,0x10}
};
enum { COUNT=sizeof profiles/sizeof profiles[0] };
typedef enum { MODE_LONG, MODE_SHORT, NEXT, NEXT_LONG, PREV_LONG, MUTE_LONG } key;
typedef struct {
 uint8_t selected, remaining;
 bool active, release, change, clock;
 uint32_t last;
} trip_state;
/* Zero initialized state. Events are debounced and emitted once per hold.
 * A profile switch waits for the old release to be transmitted. */
void mtf_key(trip_state *s,key k,uint32_t now)
{
 if(k==MUTE_LONG || k==MODE_SHORT) {
  s->active=false;
  if(s->remaining) { s->remaining=0; s->release=true; }
  if(k==MUTE_LONG) s->change=true;
  return;
 }
 if(s->change || s->release || s->remaining) return;
 if(k==PREV_LONG) { s->clock=true; s->remaining=(uint8_t)((2000u+profiles[s->selected].period-1u)/profiles[s->selected].period); s->last=now; return; }
 if(k==MODE_LONG) s->active=true;
 if(!s->active) return;
 s->last=now;
 if(k==NEXT) s->remaining=1;
 if(k==NEXT_LONG) s->remaining=(uint8_t)(((s->selected==1?1000u:2000u)+profiles[s->selected].period-1u)/profiles[s->selected].period);
}
void mtf_timeout(trip_state *s,uint32_t now)
{
 if(s->active && (uint32_t)(now-s->last)>=10000u) mtf_key(s,MODE_SHORT,now);
}
uint16_t mtf_period(const trip_state *s) { return profiles[s->selected].period; }
void mtf_label(const trip_state *s,char out[13])
{
 memset(out,' ',12);
 size_t n=strlen(profiles[s->selected].name);
 memcpy(out,profiles[s->selected].name,n);
 out[n+1]=s->active?'1':'0';
 out[12]=0;
}
void mtf_payload(const trip_state *s,uint8_t out[8])
{
 const profile *p=&profiles[s->selected];
 memset(out,0,8);
 out[0]=s->remaining && !s->clock?p->d0high:0x80;
 out[4]=s->remaining?(s->clock?0x30:p->high):s->release?(s->clock?(s->active?0x20:0xa0):p->release):(s->active)?p->idle:0xa0;
 out[7]=s->remaining?(s->clock?0x08:p->d7high):0;
 if(s->selected==2 && s->clock && s->remaining) { out[0]=0xc0; out[4]=0xb0; out[7]=0; }
 if(s->selected==5) { out[4]=(uint8_t)(0x20 | (s->remaining?0x80:0) | (s->remaining?(s->clock?0x10:8):0)); out[7]=5; }
 if(s->selected==4 && !s->remaining && !s->release) out[4]=0x20;
}
/* Advance only after successful transmission of the generated payload. */
void mtf_sent(trip_state *s)
{
 if(s->remaining) {
  if(--s->remaining==0) s->release=true;
 } else if(s->release) { s->release=false; s->clock=false; }
 if(s->change && !s->remaining && !s->release) {
  s->selected=(uint8_t)((s->selected+1u)%COUNT);
  s->change=false;
 }
}
#ifdef MTF_PROFILE_TEST
#include <assert.h>
int main(void)
{
 trip_state s={0}; char label[13]; uint8_t d[8];
 mtf_payload(&s,d); assert(d[4]==0xa0 && d[7]==0);
 for(unsigned i=0;i<COUNT;i++) {
  assert(s.selected==i);
  mtf_key(&s,MODE_LONG,0);
  mtf_label(&s,label);
  assert(strlen(label)==12 && label[strlen(profiles[i].name)+1]=='1');
  mtf_key(&s,NEXT,1); mtf_payload(&s,d);
  assert(d[4]==profiles[i].high && d[7]==(i==5?5:profiles[i].d7high));
  mtf_sent(&s); mtf_payload(&s,d);
  assert(d[4]==profiles[i].release);
  mtf_sent(&s);
  mtf_key(&s,MUTE_LONG,2); mtf_sent(&s);
  assert(!s.active);
 }
 assert(s.selected==0);
 mtf_key(&s,MODE_LONG,0); mtf_key(&s,NEXT_LONG,1);
 assert(s.remaining==10);
 mtf_key(&s,MUTE_LONG,2);
 assert(s.release && s.selected==0);
 mtf_payload(&s,d); assert(d[4]==0x20);
 mtf_sent(&s); assert(s.selected==1 && !s.active);
 mtf_key(&s,MODE_LONG,100); mtf_timeout(&s,10100);
 assert(!s.active);
 mtf_key(&s,PREV_LONG,10200); mtf_payload(&s,d);
 assert(d[4]==0x30 && d[7]==8);
 while(s.remaining) mtf_sent(&s); mtf_payload(&s,d); assert(d[4]==0xa0);
 mtf_sent(&s); assert(!s.clock);
 return 0;
}
#endif
