#include "v0113_bridge.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

volatile uint32_t n12_v0113_ticks;
extern int n12_v0113_info_fresh(void);
static N12FirstUpdate state;
static uint32_t clock_now;
static int available;
static unsigned requests;

N12FirstUpdate *n12_v0113_context(uint32_t *now){
 ++requests;
 *now=clock_now;
 return available?&state:NULL;
}
int main(void){
 uint8_t r[20]={1,2},copy[20];
 uint32_t limits[9]={10,10,10,10,10,10,10,10,10};
 N12FirstSnapshot out;
 r[10]=8;r[11]=1;r[12]=2;
 memcpy(copy,r,sizeof r);
 n12_first_reset(&state);
 n12_v0113_observe_record(NULL);
 assert(requests==0);
 n12_v0113_observe_record(r);
 assert(requests==1&&!state.clock_valid&&!memcmp(r,copy,sizeof r));
 available=1;
 clock_now=100;
 n12_v0113_observe_record(r);
 assert(requests==2&&!memcmp(r,copy,sizeof r));
 assert(n12_first_read(&state,101,limits,10,&out));
 assert((out.vehicle.fresh&1u)&&out.vehicle.fields.rpm_raw==258);
 /* A malformed record neither updates telemetry nor modifies stock data. */
 r[10]=7;r[11]=9;memcpy(copy,r,sizeof r);
 clock_now=102;
 n12_v0113_observe_record(r);
 assert(!memcmp(r,copy,sizeof r));
 assert(n12_first_read(&state,102,limits,10,&out));
 assert(out.vehicle.fields.rpm_raw==258);
 /* Owner resets on context loss. Disabled observation cannot revive it. */
 available=0;n12_first_reset(&state);
 r[10]=8;clock_now=103;
 n12_v0113_observe_record(r);
 assert(!state.clock_valid);
 assert(n12_first_read(&state,103,limits,10,&out));
 assert(!out.vehicle.fresh&&!out.body.fresh);
 available=1;clock_now=104;
 n12_v0113_observe_record(r);
 assert(n12_first_read(&state,104,limits,10,&out));
 assert((out.vehicle.fresh&1u)&&out.vehicle.fields.rpm_raw==2306);
 /* 401 freshness exists even without an active UART observation context. */
 available=0;memset(r,0,sizeof r);r[0]=1;r[1]=4;r[10]=1;
 n12_v0113_ticks=UINT32_MAX-99u;
 n12_v0113_observe_record(r);assert(n12_v0113_info_fresh());
 n12_v0113_ticks+=1999;assert(n12_v0113_info_fresh());
 n12_v0113_ticks++;assert(!n12_v0113_info_fresh());
 r[10]=0;n12_v0113_observe_record(r);assert(!n12_v0113_info_fresh());
 r[10]=1;r[8]=1;n12_v0113_observe_record(r);assert(!n12_v0113_info_fresh());
 r[8]=0;n12_v0113_observe_record(r);assert(n12_v0113_info_fresh());
 puts("V0113 bridge observer/context regression passed");
 return 0;
}
