#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "telemetry_probe_bk.c"
static unsigned checks;
#define C(x) do { assert(x); ++checks; } while(0)
int main(void) {
    const unsigned ids[]={0x201,0x420,0x265,0x433,0x285,0x400,0x460,0x2A0,0x295};
    const unsigned dlcs[]={8,8,2,8,3,8,8,4,7};
    const unsigned offsets[]={0,8,16,18,26,29,37,45,49};
    CompactProbe p,b; compact_reset(&p);
    uint8_t r[20]={0}; unsigned accepted=0;
    for(unsigned id=0;id<2048;id++) for(unsigned len=0;len<16;len++)
    for(unsigned ide=0;ide<2;ide++) for(unsigned rtr=0;rtr<2;rtr++){
        r[0]=id;r[1]=id>>8;r[8]=ide*4;r[9]=rtr*2;r[10]=len;
        for(unsigned j=0;j<8;j++)r[11+j]=(uint8_t)(id+j*37+len);
        int slot=-1;
        for(unsigned j=0;j<9;j++)if(ids[j]==id&&dlcs[j]==len&&!ide&&!rtr)slot=j;
        b=p;
        C(compact_observe(&p,r,20)==(slot>=0));
        if(slot<0){C(!memcmp(&p,&b,sizeof p));continue;}
        accepted++;
        C(p.valid==(b.valid|(1u<<slot)));
        memcpy(b.data+offsets[slot],r+11,len);b.valid|=1u<<slot;
        C(!memcmp(&p,&b,sizeof p));
    }
    C(accepted==9);C(p.valid==511);
    compact_reset(&p);BkFields v;compact_decode(&p,&v);C(!v.valid);
    p.valid=31;p.data[0]=0x12;p.data[1]=0x34;p.data[4]=0x27;p.data[5]=0x10;
    p.data[6]=57;p.data[8]=20;p.data[10]=255;p.data[16]=0x60;p.data[21]=0x43;p.data[26]=0x20;
    compact_decode(&p,&v);
    C(v.rpm_raw==0x1234);C(v.speed_centi_kmh==10000);C(v.pedal_raw==57);
    C(v.coolant_candidate_c==-20);C(v.fuel_counter==255);
    C(v.left&&v.right&&v.handbrake&&v.reverse&&v.high_beam_candidate&&v.ignition);
    printf("checks=%u accepted=%u state_bytes=%zu\n",checks,accepted,sizeof p);
}
