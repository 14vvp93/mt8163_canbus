/* V100 functional foreground with stock hardware startup and watchdog service. */
#include "runtime.c"

#define REG(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define STOCK_VOID(a) ((void (*)(void))(uintptr_t)((a)|1u))
#define STOCK_ARG(a) ((void (*)(uint32_t))(uintptr_t)((a)|1u))
#define ADC 0x40020800u

static uint32_t mmread(void *ctx,unsigned off)
{
 return REG((uintptr_t)ctx+off);
}
static void mmwrite(void *ctx,unsigned off,uint32_t v)
{
 REG((uintptr_t)ctx+off)=v;
}
/* Stock helper 2AA4: ADC channel, rank 1, sample time 5.
 * Stock 6CE4 polling loop is intentionally not called. */
static bool adc_read(unsigned channel,uint16_t *sample)
{
 typedef void (*config_t)(uint32_t,uint32_t,uint32_t,uint32_t);
 ((config_t)(uintptr_t)0x08002aa5u)(ADC,channel,1,5);
 typedef void (*adc_arg)(uint32_t,uint32_t);
 ((adc_arg)(uintptr_t)0x08002b49u)(ADC,1);
 for(unsigned i=0;i<20000u;i++) {
  if(REG(ADC)&2u) {
   ((adc_arg)(uintptr_t)0x08002a5fu)(ADC,2);
   ((adc_arg)(uintptr_t)0x08002a5fu)(ADC,16);
   uint32_t v=((uint32_t (*)(uint32_t))(uintptr_t)0x08002b73u)(ADC);
   if(v>4095u) return false;
   *sample=(uint16_t)v;
   return true;
  }
 }
 REG(ADC+8)&=~0x00500000u;
 return false;
}
static bool read_keys(void *ctx,uint16_t *value)
{
 (void)ctx;
 uint16_t secondary;
 bool ok=adc_read(4,value);
 /* Stock samples both selectors. Selector 10 is not mapped to trip keys. */
 if(ok) (void)adc_read(10,&secondary);
 return ok;
}
static void watchdog_service(void)
{
 /* Exact stock foreground 0x080076A2..76AC, every 10 ms.
  * Do not disable the watchdog or change its window. */
 unsigned count=((uint32_t (*)(void))(uintptr_t)0x08007599u)();
 if(count<127u) STOCK_ARG(0x080075b0u)(126);
}
static void stop(void){for(;;) __asm volatile("nop");}

__attribute__((section(".entry"),used,noreturn))
void v100_main(void)
{
 __asm volatile("cpsid i" ::: "memory");
 /* Stock SystemInit initially selects the loader table. */
 REG(0xe000ed08u)=0x08002800u;
 __asm volatile("dsb\nisb" ::: "memory");
 /* Preserve stock C runtime and SystemInit (including RCC/FLASH/FPU).
  * Keep interrupts disabled: our foreground owns the CAN mailboxes. */
 if((REG(0x40021004u)&0x003f07fcu)!=0x0007040cu) stop();
 /* Restore BOTH original startup calls from 0x08007ABC.
  * 0x7764 initializes the board/peripherals in stock order.
  * Stock foreground and interrupts stay disabled. */
 __asm volatile("movw r0,#16000\n1: subs r0,r0,#1\nuxth r0,r0\nbcs 1b" ::: "r0","cc","memory");
 STOCK_VOID(0x080062feu)();
 STOCK_VOID(0x08007764u)();
 REG(0xe000ed08u)=0x08002800u;
 __asm volatile("dsb\nisb" ::: "memory");
 REG(0x40006414u)=0;
 if((REG(0x40021004u)&0x003f07fcu)!=0x0007040cu ||
    REG(0x4000641cu)!=0x003c0007u || (REG(0x40006404u)&1u)) stop();
 /* Nothing is stored outside original RAM; working state is on stock stack. */
 mtf_runtime runtime={0};
 can_io can={mmread,mmwrite,(void *)0x40006400u};
 runtime.tx.io=&can;
 REG(0xe000e014u)=0xffffffu;
 REG(0xe000e018u)=0;
 REG(0xe000e010u)=5;
 uint32_t now=0,cycles=0,previous=REG(0xe000e018u),wd_due=0;
 for(;;) {
  uint32_t current=REG(0xe000e018u);
  cycles+=(previous-current)&0xffffffu;
  previous=current;
  now+=cycles/36000u;
  cycles%=36000u;
  /* Drain the accepted stock filter FIFO without forwarding vehicle data. */
  if(REG(0x4000640cu)&3u) REG(0x4000640cu)=32u;
  if((int32_t)(now-wd_due)>=0) { wd_due=now+10; watchdog_service(); }
  mtf_runtime_step(&runtime,now,read_keys,0);
 }
}
