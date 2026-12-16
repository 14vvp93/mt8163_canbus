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
 /* Candidate 201 motion is independent of 400 trip average speed. */
 BkFields motion;
 bk_reset(&s);
 C(!bk_read_motion(&s,0,20,&motion));
 uint8_t m[20]={1,2};m[10]=8;
 m[11]=0x05;m[12]=0x92;m[15]=0x13;m[16]=0x88;m[17]=0x25;
 C(bk_observe(&s,m,20,UINT32_MAX-10));
 C(bk_read_motion(&s,9,20,&motion));
 C(motion.valid==1&&motion.rpm_raw==1426&&motion.speed_centi_kmh==5000&&motion.pedal_raw==0x25);
 C(!bk_read_motion(&s,10,20,&motion));
 C(!bk_read_motion(&s,9,UINT32_MAX,&motion));
 C(motion.rpm_raw==1426&&motion.speed_centi_kmh==5000);
 for(unsigned raw=0;raw<65536;raw++){
  m[11]=m[15]=(uint8_t)(raw>>8);m[12]=m[16]=(uint8_t)raw;
  C(bk_observe(&s,m,20,raw));
  C(bk_read_motion(&s,raw,0,&motion));
  C(motion.rpm_raw==raw&&motion.speed_centi_kmh==raw);
 }
 m[10]=7;C(!bk_observe(&s,m,20,65536));C(!bk_read_motion(&s,65536,0,&motion));
 bk_reset(&s);C(!bk_read_motion(&s,65536,100,&motion));
 /* Independent ambient freshness and raw byte arithmetic. */
 BkAmbient a;
 C(!bk_read_ambient(&s,0,20,&a));
 uint8_t amb[20]={0x33,4};amb[10]=8;
 for(unsigned x=0;x<256;x++)for(unsigned y=0;y<256;y++){
  amb[16]=(uint8_t)x;amb[17]=(uint8_t)y;
  C(bk_observe(&s,amb,20,100));
  C(bk_read_ambient(&s,100,0,&a));
  C(a.c2==(uint8_t)(64*x+y/4+40));
  C(a.cd==(uint8_t)(64*x+2*(y/4)-40));
  C(a.candidate_c==(int)a.c2-100);
  C(a.renderer==(uint8_t)(2*(int)a.c2-200));
 }
 amb[16]=0;amb[17]=236;
 C(bk_observe(&s,amb,20,UINT32_MAX-10));
 C(bk_read_ambient(&s,9,20,&a)&&a.candidate_c==-1&&a.renderer==254);
 C(!bk_read_ambient(&s,10,20,&a)&&a.candidate_c==-1);
 amb[10]=7;C(!bk_observe(&s,amb,20,10));
 C(!bk_read_ambient(&s,10,20,&a));
 amb[10]=8;amb[17]=240;
 C(bk_observe(&s,amb,20,10));
 C(bk_read_ambient(&s,10,0,&a)&&a.candidate_c==0&&a.renderer==0);
 uint8_t cl[4]={0,0x22,0,24};
 C(bk_setpoint_half_raw(cl)==44);
 cl[2]=8;C(bk_setpoint_half_raw(cl)==45);
 bk_reset(&s);C(!bk_read_ambient(&s,10,100,&a));
 /* All freshness masks, including wrap and independently stale groups. */
 const uint16_t ids[]={0x201,0x420,0x265,0x433,0x285,0x400,0x460,0x2a0,0x295};
 const uint8_t dlcs[]={8,8,2,8,3,8,8,4,7};
 uint32_t limits[9];BkSnapshot snap;
 for(unsigned j=0;j<9;j++){
  uint8_t q[20]={0};q[0]=(uint8_t)ids[j];q[1]=(uint8_t)(ids[j]>>8);q[10]=dlcs[j];
  for(unsigned k=0;k<dlcs[j];k++)q[11+k]=0x55;
  C(bk_observe(&s,q,20,UINT32_MAX-9));
 }
 for(unsigned mask=0;mask<512;mask++){
  for(unsigned j=0;j<9;j++)limits[j]=(mask&(1u<<j))?10:9;
  C(bk_snapshot(&s,0,limits,&snap));
  C(snap.fresh==mask&&snap.fields.valid==mask);
  C(snap.fields.rpm_raw==((mask&1)?0x5555:0));
  C(snap.door_raw==((mask&8)?0x50:0));
  C(snap.trip.speed==((mask&32)?0x55:0));
  C(snap.restraint_raw[7]==((mask&64)?0x55:0));
  C(snap.climate.flags==((mask&128)?0x55:0));
  C(snap.ac_raw[6]==((mask&256)?0x55:0));
 }
 limits[0]=UINT32_MAX;C(!bk_snapshot(&s,0,limits,&snap)&&snap.fresh==511);
 limits[0]=10;bk_reset(&s);C(bk_snapshot(&s,0,limits,&snap)&&!snap.fresh);
 /* Expire arbitrary combinations, preserving all unrelated receipt ages.
  * A fresh mark after a complete wrap must reactivate only its own slot. */
 for(unsigned mask=0;mask<512;mask++){
  BkAge age={0};
  for(unsigned j=0;j<9;j++)bk_mark(&age,j,(mask&(1u<<j))?1u:0u);
  bk_age_expire(&age,UINT32_MAX/2u+1u);
  C(age.seen==mask);
  for(unsigned j=0;j<9;j++){
   C(bk_fresh(&age,j,UINT32_MAX/2u+1u,UINT32_MAX/2u)==!!(mask&(1u<<j)));
   C(!bk_fresh(&age,j,0,UINT32_MAX));
  }
  bk_age_expire(&age,UINT32_MAX);
  C(!age.seen);
  bk_age_expire(&age,0);C(!age.seen);
  bk_mark(&age,mask%9,0);C(age.seen==(1u<<(mask%9)));
 }
 printf("checks=%u integrated_state_bytes=%zu\n",checks,sizeof s);
}
