#include "trip.h"
#include <string.h>
/* Pure application state; input events and successful TX ticks supplied by board layer. */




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
 memcpy(out,s->active?"TripComputer":"            ",13);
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
/* Independent application adapter. Board supplies raw ADC key events and CAN TX. */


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
  if(raw==0x11) mtf_key(&a->trip,age>=MTF_MODE_HOLD_MS?MODE_LONG:MODE_SHORT,now);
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
  else if(age>=(a->held==0x11?MTF_MODE_HOLD_MS:MTF_HOLD_MS)) {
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
/* Board callback must report actual successful TX, not mailbox acceptance.
 * One foreground owner; call repeatedly with monotonic milliseconds. */


static void mtf_group(mtf_service *s)
{
 mtf_lcd(&s->app,s->data[1],s->data[2]); mtf_payload(&s->app.trip,s->data[0]);
 s->ids[0]=0x28f; s->ids[1]=0x290; s->ids[2]=0x291;
 s->count=3; s->index=0;
}
/* Events must be delivered only between groups to preserve pulse accounting. */
bool mtf_service_input(mtf_service *s,uint8_t raw,uint8_t marker,uint32_t now)
{
 if(s->count) return false;
 uint8_t before=s->app.trip.remaining;
 mtf_input(&s->app,raw,marker,now);
 if(s->dis_phase==2 && !before && s->app.trip.remaining>1) s->due=now;
 if(s->dis_phase==2 && !s->info_stage && s->app.trip.remaining==1 && !s->app.trip.clock && raw==0x13 && !marker) { s->info_stage=1; s->due=now; }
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
  s->started=true; s->due=now+MTF_PERIOD;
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
