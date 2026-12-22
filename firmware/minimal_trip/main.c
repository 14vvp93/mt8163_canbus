/* Experimental integrated image. Not an approved vehicle release.
 * Reuse stock clock if present, otherwise initialize from reset clock.
 * ADC clock qualification remains a board prerequisite. */
#include "runtime.c"
#include "board.c"
#include "clock.c"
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
static clock_io clockbus={mmread,mmwrite,(void *)0x40021000u};
static bool adc_available;
static bool read_keys(void *ctx,uint16_t *value)
{
 return adc_available && mtf_board_adc_read(ctx,value);
}
static void stop(void){for(;;) __asm volatile("nop");}
void mtf_main(void)
{
 /* Fail closed unless stock PLL and bus divisors are present. */
 if((mmread(0,0x40021004u)&0x003f07fcu)!=0x0007040cu) {
  /* Conservative flash wait states before increasing HCLK. */
  mmwrite(0,0x40022000u,(mmread(0,0x40022000u)&~7u)|2u);
  if(!mtf_clock36(&clockbus)) stop();
 }
 mmwrite(0,0x40021018u,mmread(0,0x40021018u)|0x5u);
 mmwrite(0,0x4002101cu,mmread(0,0x4002101cu)|0x02000000u);
 /* V0113 0x4d0 -> 0x43fc, 0x2e8, 0x43a4. */
 field(&board,0x40021014u,0x1000u,0x1000u);
 field(&board,0x4002102cu,0x1f0u,0);
 field(&board,0x4002102cu,0xfu,7);
 field(&board,0x4002102cu,0x3f000u,0x27000u);
 /* Stock CAN reset: 0x08003fde toggles RCC APB1 reset bit 25. */
 field(&board,0x40021010u,0x02000000u,0x02000000u);
 field(&board,0x40021010u,0x02000000u,0);
 mtf_board_pins(&board);
 adc_available=mtf_board_adc_init(&board);
 /* Active TX deliberately gated until board qualification. */
#ifdef MTF_ENABLE_TX
 if(!mtf_can_active(&can)) stop();
 runtime.tx.io=&can;
#else
 if(!mtf_can_silent(&can)) stop();
#endif
 /* Free-running SysTick: accumulate elapsed cycles rather than COUNTFLAG.
  * Foreground must sample at least once per 466 ms at 36 MHz. */
 mmwrite(0,0xe000e014u,0xffffffu);
 mmwrite(0,0xe000e018u,0);
 mmwrite(0,0xe000e010u,5);
 uint32_t now=0, cycles=0, previous=mmread(0,0xe000e018u);
 for(;;) {
  uint32_t current=mmread(0,0xe000e018u);
  cycles+=(previous-current)&0xffffffu;
  previous=current;
  now+=cycles/36000u;
  cycles%=36000u;
#ifdef MTF_ENABLE_TX
  mtf_runtime_step(&runtime,now,read_keys,&board);
#else
  uint16_t value;
  if((int32_t)(now-runtime.sample_due)>=0) {
   runtime.sample_due=now+10;
   if(read_keys(&board,&value))
    (void)mtf_keys_sample(&runtime.keys,value,now,runtime.events);
  }
#endif
 }
}
