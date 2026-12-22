/* Experimental integrated image. Not an approved vehicle release.
 * Bootloader handoff must provide the stock 36 MHz clock and ADC clock. */
#include "runtime.c"
#include "board.c"
static uint32_t mmread(void *ctx,unsigned off)
{
 return *(volatile uint32_t *)((uintptr_t)ctx+off);
}
static void mmwrite(void *ctx,unsigned off,uint32_t v)
{
 *(volatile uint32_t *)((uintptr_t)ctx+off)=v;
}
static mtf_runtime runtime;
static can_io can={mmread,mmwrite,(void *)0x40006400u};
static board_io board={mmread,mmwrite,0};
static void stop(void){for(;;) __asm volatile("nop");}
void mtf_main(void)
{
 /* Fail closed unless stock PLL and bus divisors are present. */
 if((mmread(0,0x40021004u)&0x003f070cu)!=0x0007040cu) stop();
 mmwrite(0,0x40021018u,mmread(0,0x40021018u)|0x204u);
 mmwrite(0,0x4002101cu,mmread(0,0x4002101cu)|0x02000000u);
 if(!mtf_board_adc_init(&board)) stop();
 mtf_board_pins(&board);
 if(!mtf_can_silent(&can)) stop();
 /* Active TX deliberately gated until board qualification. */
#ifdef MTF_ENABLE_TX
 if(!mtf_can_active(&can)) stop();
 runtime.tx.io=&can;
#endif
 mmwrite(0,0xe000e014u,35999u);
 mmwrite(0,0xe000e018u,0);
 mmwrite(0,0xe000e010u,5);
 uint32_t now=0;
 for(;;) {
  if(mmread(0,0xe000e010u)&0x10000u) ++now;
#ifdef MTF_ENABLE_TX
  mtf_runtime_step(&runtime,now,mtf_board_adc_read,&board);
#else
  uint16_t value;
  if((int32_t)(now-runtime.sample_due)>=0) {
   runtime.sample_due=now+10;
   if(mtf_board_adc_read(&board,&value))
    (void)mtf_keys_sample(&runtime.keys,value,now,runtime.events);
  }
#endif
 }
}
