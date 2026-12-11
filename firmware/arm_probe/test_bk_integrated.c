#include <assert.h>
#include <stdio.h>
#include "bk_integrated.c"
static unsigned checks;
#define C(x) do {assert(x);++checks;}while(0)
int main(void){
 BkState s;bk_reset(&s); BkTrip t; BkClimate c;
 C(!bk_read_trip(&s,0,100,&t));
 uint8_t r[20]={0};r[1]=4;r[10]=8;
 r[11]=1;r[12]=34;r[13]=255;r[14]=254;r[15]=0;r[16]=121;r[17]=255;r[18]=254;
 C(bk_observe(&s,r,20,UINT32_MAX-10));
 C(bk_read_trip(&s,9,20,&t));C(t.available==2);C(t.speed==34&&t.average==121);
 C(!bk_read_trip(&s,10,20,&t));
 r[10]=7;C(!bk_observe(&s,r,20,10));C(!bk_read_trip(&s,10,20,&t));
 r[0]=0xa0;r[1]=2;r[10]=4;r[11]=0;r[12]=0x22;r[13]=1;r[14]=24;
 C(bk_observe(&s,r,20,50));C(bk_read_climate(&s,50,0,&c));
 C(c.fan==2&&c.setpoint_bcd==22&&c.setpoint_valid&&c.airflow_code==16);
 r[12]=0xfa;C(bk_observe(&s,r,20,51));C(bk_read_climate(&s,51,0,&c));C(!c.setpoint_valid);
 for(unsigned a=0;a<256;a++)for(unsigned b=0;b<256;b++)C(bk_fuel_delta(a,b)==(b>=a?b-a:256+b-a));
 bk_reset(&s);C(!bk_read_climate(&s,51,100,&c));
 printf("checks=%u integrated_state_bytes=%zu\n",checks,sizeof s);
}
