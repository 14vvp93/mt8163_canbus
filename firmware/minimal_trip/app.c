#include "../trip/trip.c"
#ifdef MTF_APP_TEST
#include <assert.h>
int main(void)
{
 mtf_app a={0}; uint8_t x[8],y[8];
 mtf_lcd(&a,x,y);
 assert(!memcmp(x+1,"       ",7) && !memcmp(y+1,"     ",5));
 mtf_input(&a,0x11,1,0); mtf_app_tick(&a,699); assert(!a.trip.active);
 mtf_app_tick(&a,700);
 assert(a.trip.active);
 mtf_input(&a,0x11,0,1100); assert(a.trip.active);
 mtf_lcd(&a,x,y); assert(!memcmp(x+1,"TripCom",7) && !memcmp(y+1,"puter",5));
 mtf_input(&a,0x13,1,1200); mtf_input(&a,0x13,0,1300);
 assert(a.trip.remaining==1);
 mtf_sent(&a.trip); mtf_sent(&a.trip);
 mtf_input(&a,0x16,1,1400); mtf_app_tick(&a,3400);
 mtf_input(&a,0x16,0,3600); assert(a.trip.active && !a.held);
 mtf_input(&a,0x12,1,4000); mtf_app_tick(&a,4699);
 assert(!a.fired && !a.trip.remaining);
 mtf_app_tick(&a,4700); assert(a.fired && a.trip.clock && a.trip.remaining==10);
 mtf_app_tick(&a,5050); mtf_input(&a,0x12,0,5100);
 assert(a.trip.clock && a.trip.remaining==10);
 for(unsigned i=0;i<11;i++) mtf_sent(&a.trip);
 mtf_input(&a,0x12,1,5110); mtf_input(&a,0x12,0,5190);
 assert(a.trip.clock && a.trip.remaining==1);
 mtf_sent(&a.trip); mtf_sent(&a.trip);
 mtf_input(&a,0x11,1,5200); mtf_input(&a,0x11,0,6300);
 mtf_input(&a,0x13,1,6400); mtf_app_tick(&a,7099);
 assert(!a.fired && !a.trip.remaining);
 mtf_app_tick(&a,7100); assert(a.fired && a.trip.remaining==10);
 mtf_app_tick(&a,7450); mtf_input(&a,0x13,0,7500);
 assert(a.trip.remaining==10 && !a.trip.clock);
 for(unsigned i=0;i<11;i++) mtf_sent(&a.trip);
 mtf_input(&a,0x13,1,7600); mtf_app_tick(&a,8300);
 assert(a.fired && a.trip.remaining==10);
 for(unsigned i=0;i<11;i++) mtf_sent(&a.trip);
 mtf_app_tick(&a,9000); mtf_input(&a,0x13,0,9100);
 assert(!a.trip.remaining && !a.trip.release);
 return 0;
}
#endif
