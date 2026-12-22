/* Experimental N32 bxCAN register core. Board clocks and pins are external.
 * Silent mode only. Register semantics require SDK/board verification. */
#include <stdint.h>
#include <stdbool.h>

#define MCTRL 0x00u
#define MSTS  0x04u
#define RF0   0x0cu
#define BTR   0x1cu
#define RX0   0x1b0u

typedef struct {
    uint32_t (*read)(void *, unsigned);
    void (*write)(void *, unsigned, uint32_t);
    void *ctx;
} can_io;

static bool wait_bit(can_io *io, unsigned reg, uint32_t mask, bool set)
{
    for (unsigned i=0;i<10000;i++)
        if (!!(io->read(io->ctx,reg)&mask)==set) return true;
    return false;
}

/* Caller must keep physical TX isolated until board qualification.
 * Filter configuration and GPIO/clock setup are not performed here. */
bool mtf_can_silent(can_io *io)
{
    io->write(io->ctx,MCTRL,(io->read(io->ctx,MCTRL)&~2u)|1u);
    if (!wait_bit(io,MSTS,1,true)) return false;
    io->write(io->ctx,BTR,0x803c0007u);
    io->write(io->ctx,MCTRL,io->read(io->ctx,MCTRL)&~1u);
    return wait_bit(io,MSTS,1,false);
}

/* Bank zero, standard data frames only; ID mask accepts all standard IDs.
 * Must be called with CAN in initialization mode and TX isolated. */
void mtf_can_filter(can_io *io)
{
    io->write(io->ctx,0x200,io->read(io->ctx,0x200)|1u);
    io->write(io->ctx,0x21c,io->read(io->ctx,0x21c)&~1u);
    io->write(io->ctx,0x204,io->read(io->ctx,0x204)&~1u);
    io->write(io->ctx,0x20c,io->read(io->ctx,0x20c)|1u);
    io->write(io->ctx,0x214,io->read(io->ctx,0x214)&~1u);
    io->write(io->ctx,0x240,0u);
    io->write(io->ctx,0x244,6u);
    io->write(io->ctx,0x21c,io->read(io->ctx,0x21c)|1u);
    io->write(io->ctx,0x200,io->read(io->ctx,0x200)&~1u);
}

bool mtf_can_receive(can_io *io, uint16_t *id, uint8_t *len, uint8_t data[8])
{
    if (!(io->read(io->ctx,RF0)&3u)) return false;
    uint32_t r=io->read(io->ctx,RX0);
    uint32_t n=io->read(io->ctx,RX0+4)&15u;
    uint32_t lo=io->read(io->ctx,RX0+8);
    uint32_t hi=io->read(io->ctx,RX0+12);
    io->write(io->ctx,RF0,32u);
    if ((r&6u)||n>8) return false;
    *id=(uint16_t)(r>>21);
    *len=(uint8_t)n;
    for(unsigned i=0;i<8;i++)
        data[i]=i<n?(uint8_t)((i<4?lo:hi)>>(8*(i%4))):0;
    return true;
}

#ifdef MTF_CAN_TEST
#include <assert.h>
typedef struct { uint32_t r[160]; bool ack; } mock;
static uint32_t rd(void *p,unsigned a){return ((mock*)p)->r[a/4];}
static void wr(void *p,unsigned a,uint32_t v){
    mock *m=p; m->r[a/4]=v;
    if(a==MCTRL && m->ack) m->r[MSTS/4]=v&1u;
}
int main(void){
    mock m={0}; can_io io={rd,wr,&m};
    assert(!mtf_can_silent(&io));
    m.ack=true;
    assert(mtf_can_silent(&io));
    assert(m.r[BTR/4]==0x803c0007u);
    mtf_can_filter(&io);
    assert(m.r[0x244/4]==6 && (m.r[0x21c/4]&1));
    uint16_t id; uint8_t len,d[8];
    assert(!mtf_can_receive(&io,&id,&len,d));
    m.r[RF0/4]=1; m.r[RX0/4]=0x401u<<21;
    m.r[(RX0+4)/4]=2; m.r[(RX0+8)/4]=0x1234;
    assert(mtf_can_receive(&io,&id,&len,d));
    assert(id==0x401 && len==2 && d[0]==0x34 && d[1]==0x12 && d[2]==0);
    return 0;
}
#endif
