/* Static N32G43x clock candidate from RAISE_CLOCK_CAN_TIMING_VERIFIED.
 * Not called by startup until exact SDK and flash latency are verified. */
#include <stdint.h>
#include <stdbool.h>
typedef struct {
 uint32_t (*read)(void *,unsigned);
 void (*write)(void *,unsigned,uint32_t);
 void *ctx;
} clock_io;
static bool wait(clock_io *io,unsigned reg,uint32_t mask,uint32_t value)
{
 for(unsigned i=0;i<100000;i++)
  if((io->read(io->ctx,reg)&mask)==value) return true;
 return false;
}
/* Preconditions: reset clock state, PLL off, qualified flash latency. */
bool mtf_clock36(clock_io *io)
{
 uint32_t cfg=io->read(io->ctx,4);
 /* Normalize loader clock state: switch to ready HSI before stopping PLL. */
 io->write(io->ctx,0,io->read(io->ctx,0)|1u);
 if(!wait(io,0,2u,2u)) return false;
 io->write(io->ctx,4,cfg&~3u);
 if(!wait(io,4,12u,0)) return false;
 io->write(io->ctx,0,io->read(io->ctx,0)&~(1u<<24));
 if(!wait(io,0,1u<<25,0)) return false;
 cfg=io->read(io->ctx,4);
 io->write(io->ctx,0,io->read(io->ctx,0)|(1u<<16));
 if(!wait(io,0,1u<<17,1u<<17)) return false;
 cfg=(cfg&0xf8ffc000u);
 cfg=(cfg&0xf7c0ffffu)|0x70400u;
 io->write(io->ctx,4,cfg);
 /* V0113 0x08006e04: clear PLLHSIPRE before enabling PLL. */
 io->write(io->ctx,0x40,io->read(io->ctx,0x40)&~3u);
 io->write(io->ctx,0,io->read(io->ctx,0)|(1u<<24));
 if(!wait(io,0,1u<<25,1u<<25)) return false;
 io->write(io->ctx,4,(io->read(io->ctx,4)&~3u)|3u);
 return wait(io,4,12u,12u);
}
