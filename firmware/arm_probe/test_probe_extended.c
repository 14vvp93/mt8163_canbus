#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "telemetry_probe_extended.c"

static unsigned checks;
#define CHECK(x) do { assert(x); ++checks; } while (0)

int main(void) {
    Probe p, before;
    uint8_t r[20] = {0};
    uint16_t out[2] = {0xaaaa,0xbbbb};
    memset(&p, 0xff, sizeof p);
    probe_reset(&p);
    CHECK(!probe_raw201(&p,out));
    CHECK(out[0]==0xaaaa && out[1]==0xbbbb);
    unsigned accepted=0;
    for (unsigned id=0;id<2048;++id) {
        r[0]=id; r[1]=id>>8;
        for(unsigned len=0;len<16;++len) {
            r[10]=len;
            for(unsigned ide=0;ide<2;++ide) for(unsigned rtr=0;rtr<2;++rtr) {
                r[8]=ide*4; r[9]=rtr*2;
                for(unsigned i=0;i<8;++i)r[11+i]=(uint8_t)(id+i*37+len);
                before=p;
                int expected=!ide&&!rtr&&((id==0x201&&len==8)||(id==0x420&&len==8)||(id==0x265&&len==2)||(id==0x433&&len==8)||(id==0x285&&len==3)||(id==0x400&&len==8)||(id==0x460&&len==8));
                int got=probe_observe(&p,r,sizeof r);
                CHECK(got==expected);
                if(!expected) { CHECK(memcmp(&p,&before,sizeof p)==0); continue; }
                ++accepted;
                unsigned slot=id==0x201?0:id==0x420?1:id==0x265?2:id==0x433?3:id==0x285?4:id==0x400?5:6;
                CHECK(p.frames[slot].valid);
                for(unsigned i=0;i<8;++i) CHECK(p.frames[slot].data[i]==(i<len?r[11+i]:0));
                for(unsigned i=0;i<7;++i) if(i!=slot) CHECK(memcmp(&p.frames[i],&before.frames[i],sizeof(Sample))==0);
            }
        }
    }
    CHECK(accepted==7);
    for(unsigned n=0;n<20;++n) { before=p; CHECK(!probe_observe(&p,r,n)); CHECK(memcmp(&p,&before,sizeof p)==0); }
    r[0]=1;r[1]=2;r[8]=r[9]=0;r[10]=8;
    r[11]=0x12;r[12]=0x34;r[15]=0xab;r[16]=0xcd;
    CHECK(probe_observe(&p,r,20)); CHECK(probe_raw201(&p,out)); CHECK(out[0]==0x1234&&out[1]==0xabcd);
    for(unsigned i=2;i<4;++i){r[i]=1;before=p;CHECK(!probe_observe(&p,r,20));CHECK(memcmp(&p,&before,sizeof p)==0);r[i]=0;}
    CHECK(!probe_observe(&p,r,21));
    probe_reset(&p); for(unsigned i=0;i<sizeof p;++i) CHECK(((uint8_t*)&p)[i]==0);
    printf("checks=%u accepted=%u state_bytes=%zu\n",checks,accepted,sizeof p);
    return 0;
}
