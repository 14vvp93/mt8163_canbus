/* N32 board register candidate, based on V0113 GPIO/ADC audits.
 * Caller enables peripheral clocks and qualifies ADC clock before init. */
#include <stdint.h>
#include <stdbool.h>
typedef struct {
 uint32_t (*read)(void *,unsigned);
 void (*write)(void *,unsigned,uint32_t);
 void *ctx;
} board_io;
#define GPIOA 0x40010800u
#define ADC4 0x40020800u
static void field(board_io *b,uint32_t a,uint32_t mask,uint32_t v)
{
 b->write(b->ctx,a,(b->read(b->ctx,a)&~mask)|(v&mask));
}
static bool board_wait(board_io *b,uint32_t a,uint32_t mask,uint32_t v)
{
 for(unsigned i=0;i<100000;i++)
  if((b->read(b->ctx,a)&mask)==v) return true;
 return false;
}
void mtf_board_pins(board_io *b)
{
 /* V0113 0x08002e28: PA11 input, PA12 AF1 output. */
 field(b,GPIOA+0x0c,(3u<<6)|(3u<<22)|(3u<<24),0);
 field(b,GPIOA+4,(1u<<11)|(1u<<12),0);
 field(b,GPIOA+0x24,(15u<<12)|(15u<<16),(1u<<12)|(1u<<16));
 field(b,GPIOA+0x2c,3u<<24,1u<<24);
 field(b,GPIOA,(3u<<6)|(3u<<22)|(3u<<24),(3u<<6)|(2u<<24));
}
bool mtf_board_adc_init(board_io *b)
{
 /* Stock 0x414: configure before enabling ADC. */
 field(b,ADC4+0x60,0x28,0x28);
 field(b,ADC4+4,~0xfff0feffu,0);
 field(b,ADC4+8,~0xfff1f7fdu,0x000e0000u);
 field(b,ADC4+0x2c,15u<<20,0);
 field(b,ADC4+8,1,1);
 for(volatile unsigned i=0;i<511;i++) {}
 if(!board_wait(b,ADC4+0x58,0x20,0x20)) return false;
 if(!b->read(b->ctx,ADC4+0x54)) field(b,ADC4+8,4,4);
 for(volatile unsigned i=0;i<511;i++) {}
 for(unsigned i=0;i<100000;i++)
  if(!(b->read(b->ctx,ADC4+8)&4) || b->read(b->ctx,ADC4+0x54)) return true;
 return false;
}
bool mtf_board_adc_read(void *ctx,uint16_t *value)
{
 board_io *b=ctx;
 field(b,ADC4+0x10,7u<<12,5u<<12);
 field(b,ADC4+0x34,31,4);
 field(b,ADC4+8,0x00500000u,0x00500000u);
 if(!board_wait(b,ADC4,2,2)) return false;
 *value=(uint16_t)(b->read(b->ctx,ADC4+0x4c)&0xfffu);
 field(b,ADC4,0x12,0);
 return true;
}
