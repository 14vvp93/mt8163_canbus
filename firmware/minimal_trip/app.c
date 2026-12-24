/* Independent application adapter. Board supplies raw ADC key events and CAN TX. */
#include "profiles.c"
enum { MTF_HOLD_MS=700 };
typedef struct {
 trip_state trip;
 uint32_t since;
 uint8_t held;
 bool fired;
} mtf_app;
void mtf_input(mtf_app *a,uint8_t raw,uint8_t marker,uint32_t now)
{
 if(marker>2 || (raw!=0x11 && raw!=0x12 && raw!=0x13)) return;
 if(marker) {
  if(!a->held) { a->held=raw; a->since=now; a->fired=false; }
  return;
 }
 if(a->held!=raw) return;
 uint32_t age=now-a->since;
 if(!a->fired && age<5000u) {
  if(raw==0x11) mtf_key(&a->trip,age>=MTF_HOLD_MS?MODE_LONG:MODE_SHORT,now);
  if(raw==0x13) mtf_key(&a->trip,age>=MTF_HOLD_MS?NEXT_LONG:NEXT,now);
  if(raw==0x12) mtf_key(&a->trip,age>=MTF_HOLD_MS?PREV_LONG:PREV_SHORT,now);
 }
 a->held=0;
}
void mtf_app_tick(mtf_app *a,uint32_t now)
{
 if(a->held && !a->fired) {
  uint32_t age=now-a->since;
  if(age>=5000u) a->fired=true;
  else if(age>=MTF_HOLD_MS) {
   mtf_key(&a->trip,a->held==0x11?MODE_LONG:a->held==0x13?NEXT_LONG:PREV_LONG,now); a->fired=true;
  }
 }
 mtf_timeout(&a->trip,now);
}
/* Existing C0/87 layout: seven characters followed by five and two zeros. */
void mtf_lcd(const mtf_app *a,uint8_t first[8],uint8_t second[8])
{
 char label[13]; mtf_label(&a->trip,label);
 first[0]=0xc0; second[0]=0x87;
 memcpy(first+1,label,7); memcpy(second+1,label+7,5);
 second[6]=second[7]=0;
}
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
