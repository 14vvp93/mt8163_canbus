#include "../trip/trip.c"
#ifdef MTF_APP_TEST
#include <assert.h>
int main(void)
{
 mtf_app a={0}; uint8_t x[8],y[8];
 mtf_lcd(&a,x,y);
 assert(!memcmp(x+1,"       ",7) && !memcmp(y+1,"     ",5));
 mtf_input(&a,0x11,1,0); mtf_app_tick(&a,1499); assert(!a.trip.active);
 mtf_app_tick(&a,1500);
 assert(a.trip.active);
 mtf_input(&a,0x11,0,1501); assert(a.trip.active);
 mtf_lcd(&a,x,y); assert(!memcmp(x+1,"TripCom",7) && !memcmp(y+1,"puter",5));
 mtf_input(&a,0x13,1,1600); mtf_input(&a,0x13,0,1700);
 assert(a.trip.remaining==1);
 mtf_sent(&a.trip); mtf_sent(&a.trip);
 mtf_input(&a,0x16,1,1800); mtf_app_tick(&a,3400);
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
 mtf_input(&a,0x11,1,5200); mtf_input(&a,0x11,0,6700);
 mtf_input(&a,0x13,1,6800); mtf_app_tick(&a,7499);
 assert(!a.fired && !a.trip.remaining);
 mtf_app_tick(&a,7500); assert(a.fired && a.trip.remaining==10);
 mtf_app_tick(&a,7550); mtf_input(&a,0x13,0,7600);
 assert(a.trip.remaining==10 && !a.trip.clock);
 for(unsigned i=0;i<11;i++) mtf_sent(&a.trip);
 mtf_input(&a,0x13,1,7700); mtf_app_tick(&a,8400);
 assert(a.fired && a.trip.remaining==10);
 for(unsigned i=0;i<11;i++) mtf_sent(&a.trip);
 mtf_app_tick(&a,9000); mtf_input(&a,0x13,0,9100);
 assert(!a.trip.remaining && !a.trip.release);
 mtf_app mode={0};
 mtf_input(&mode,0x11,1,0); mtf_input(&mode,0x11,0,1499); assert(!mode.trip.active);
 mtf_input(&mode,0x11,1,2000); mtf_input(&mode,0x11,0,3500); assert(mode.trip.active);
 mtf_input(&mode,0x11,1,3600); mtf_input(&mode,0x11,0,3700); assert(!mode.trip.active);
 return 0;
}
#endif
