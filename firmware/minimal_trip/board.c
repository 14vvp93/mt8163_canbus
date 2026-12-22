/* N32 board register candidate, based on V0113 GPIO/ADC audits.
 * Caller enables peripheral clocks and qualifies ADC clock before init. */
#include <stdint.h>
#include <stdbool.h>
typedef struct {
 uint32_t (*read)(void *,uint32_t);
 void (*write)(void *,uint32_t,uint32_t);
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
 /* PA3 analog; PA11/12 AF1, no pulls, push-pull. */
 field(b,GPIOA+0x0c,(3u<<6)|(3u<<22)|(3u<<24),0);
 field(b,GPIOA+4,(1u<<11)|(1u<<12),0);
 field(b,GPIOA+0x24,(15u<<12)|(15u<<16),(1u<<12)|(1u<<16));
 field(b,GPIOA,(3u<<6)|(3u<<22)|(3u<<24),(3u<<6)|(2u<<22)|(2u<<24));
}
bool mtf_board_adc_init(board_io *b)
{
 field(b,ADC4+8,0x000e0001u,0x000e0001u);
 field(b,ADC4+0x2c,15u<<20,0);
 if(!board_wait(b,ADC4+0x58,0x20,0x20)) return false;
 field(b,ADC4+8,4,4);
 return board_wait(b,ADC4+8,4,0);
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
