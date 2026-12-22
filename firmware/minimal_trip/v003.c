/* Minimal foreground on the exact V0113 reset/scatter-load and peripheral init.
 * Only our foreground executes; stock application loop is never entered. */
#include "runtime.c"

#define REG(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define STOCK_VOID(a) ((void (*)(void))(uintptr_t)((a)|1u))
#define STOCK_ARG(a) ((void (*)(uint32_t))(uintptr_t)((a)|1u))

static uint32_t mmread(void *ctx,unsigned off)
{
 return REG((uintptr_t)ctx+off);
}
static void mmwrite(void *ctx,unsigned off,uint32_t v)
{
 REG((uintptr_t)ctx+off)=v;
}
static bool read_keys(void *ctx,uint16_t *value)
{
 (void)ctx;
 /* Stock file offset 0x4564, flash mapping 0x08002780.
  * Conversion and classification write the raw channel sample to stock RAM. */
 STOCK_ARG(0x08006ce4u)(4);
 uint32_t sample=REG(0x20001114u);
 if(sample>4095u) return false;
 *value=(uint16_t)sample;
 return true;
}
static void stop(void){for(;;) __asm volatile("nop");}

__attribute__((section(".entry"),used,noreturn))
void v003_main(void)
{
 __asm volatile("cpsid i" ::: "memory");
 /* Stock SystemInit initially selects the loader table. */
 REG(0xe000ed08u)=0x08002800u;
 __asm volatile("dsb\nisb" ::: "memory");
 /* Preserve stock C runtime and SystemInit (including RCC/FLASH/FPU).
  * Keep interrupts disabled: our foreground owns the CAN mailboxes. */
 if((REG(0x40021004u)&0x003f07fcu)!=0x0007040cu) stop();
 /* First hardware initialization from the actual application main. */
 STOCK_VOID(0x080062feu)();
 REG(0xe000ed08u)=0x08002800u;
 __asm volatile("dsb\nisb" ::: "memory");
 /* Stock CAN setup: clock, GPIO, reset, BTR, filters, queue init. */
 STOCK_ARG(0x08002dccu)(125);
 /* No stock IRQ may consume our mailbox completion. */
 REG(0x40006414u)=0;
 if(REG(0x4000641cu)!=0x003c0007u || (REG(0x40006404u)&1u)) stop();
 /* Stock ADC clock, PA3/PB1, power-up and calibration. */
 STOCK_VOID(0x08002c50u)();
 /* Nothing is stored outside original RAM; working state is on stock stack. */
 mtf_runtime runtime={0};
 can_io can={mmread,mmwrite,(void *)0x40006400u};
 runtime.tx.io=&can;
 REG(0xe000e014u)=0xffffffu;
 REG(0xe000e018u)=0;
 REG(0xe000e010u)=5;
 uint32_t now=0,cycles=0,previous=REG(0xe000e018u);
 for(;;) {
  uint32_t current=REG(0xe000e018u);
  cycles+=(previous-current)&0xffffffu;
  previous=current;
  now+=cycles/36000u;
  cycles%=36000u;
  /* Drain the accepted stock filter FIFO without forwarding vehicle data. */
  if(REG(0x4000640cu)&3u) REG(0x4000640cu)=32u;
  mtf_runtime_step(&runtime,now,read_keys,0);
 }
}
