#include "../trip/trip.c"
#ifdef MTF_PROFILE_TEST
#include <assert.h>
int main(void) {
 trip_state s={0}; char label[13]; uint8_t d[8];
 mtf_payload(&s,d); assert(d[4]==0xa0 && d[7]==0);
 mtf_key(&s,MODE_LONG,0); mtf_label(&s,label); assert(!strcmp(label,"TripComputer"));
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
