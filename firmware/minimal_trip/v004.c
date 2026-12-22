/* V004 diagnostic foreground: bounded ADC, uptime and RCC reset flags.
 * No INFO/CLOCK commands. Same V003 startup and neutral display group. */
#include "can.c"
#include <string.h>

#define REG(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define STOCK_VOID(a) ((void (*)(void))(uintptr_t)((a)|1u))
#define STOCK_ARG(a) ((void (*)(uint32_t))(uintptr_t)((a)|1u))
#define ADC 0x40020800u
#define RCC_CSR 0x40021024u

static void hex(char *out,unsigned v,unsigned n)
{
 const char digits[]="0123456789ABCDEF";
 while(n) { out[--n]=digits[v&15u]; v>>=4; }
}
static void sample_text(char *out,uint16_t v)
{
 if(v>4095u) memcpy(out,"---",3);
 else hex(out,v,3);
}
static void make_group(uint8_t d[4][8],uint16_t a,uint16_t b,uint32_t now,uint8_t reset)
{
 char label[12]="--- --- 0000";
 sample_text(label,a); sample_text(label+4,b);
 unsigned sec=(now/1000u)%100u;
 label[8]=(char)('0'+sec/10u); label[9]=(char)('0'+sec%10u);
 hex(label+10,reset,2);
 memset(d,0,32);
 d[0][0]=0x80; d[0][4]=0xa0;
 d[1][0]=0xc0; memcpy(d[1]+1,label,7);
 d[2][0]=0x87; memcpy(d[2]+1,label+7,5);
 d[3][4]=0x20;
}
#ifdef MTF_V004_TEST
#include <assert.h>
int main(void)
{
 uint8_t d[4][8];
 make_group(d,0x123,0xabc,42000,0x28);
 assert(!memcmp(d[1]+1,"123 ABC",7));
 assert(!memcmp(d[2]+1," 4228",5));
 assert(d[0][0]==0x80 && d[0][4]==0xa0 && d[3][4]==0x20);
 make_group(d,0xffff,0xfff,101000,0);
 assert(!memcmp(d[1]+1,"--- FFF",7));
 assert(!memcmp(d[2]+1," 0100",5));
 return 0;
}
#else
static uint32_t mmread(void *ctx,unsigned off)
{ return REG((uintptr_t)ctx+off); }
static void mmwrite(void *ctx,unsigned off,uint32_t v)
{ REG((uintptr_t)ctx+off)=v; }

/* Stock helper 2AA4: ADC channel, rank 1, sample time 5.
 * Stock 6CE4 polling loop is intentionally not called. */
static bool adc_read(unsigned channel,uint16_t *sample)
{
 typedef void (*config_t)(uint32_t,uint32_t,uint32_t,uint32_t);
 ((config_t)(uintptr_t)0x08002aa5u)(ADC,channel,1,5);
 REG(ADC)=0x7fu&~0x12u;
 REG(ADC+8)|=0x00500000u;
 for(unsigned i=0;i<20000u;i++) {
  if(REG(ADC)&2u) {
   REG(ADC)=0x7fu&~0x12u;
   uint32_t v=REG(ADC+0x4c)&0xffffu;
   if(v>4095u) return false;
   *sample=(uint16_t)v;
   return true;
  }
 }
 REG(ADC+8)&=~0x00500000u;
 return false;
}
static void stop(void){for(;;) __asm volatile("nop");}

__attribute__((section(".entry"),used,noreturn))
void v004_main(void)
{
 __asm volatile("cpsid i" ::: "memory");
 REG(0xe000ed08u)=0x08002800u;
 __asm volatile("dsb\nisb" ::: "memory");
 uint8_t reset=(uint8_t)(REG(RCC_CSR)>>24);
 /* Same reset-flag clear operation as stock 0x08007A6C. */
 REG(RCC_CSR)|=1u<<24;
 if((REG(0x40021004u)&0x003f07fcu)!=0x0007040cu) stop();
 STOCK_VOID(0x080062feu)();
 REG(0xe000ed08u)=0x08002800u;
 __asm volatile("dsb\nisb" ::: "memory");
 STOCK_ARG(0x08002dccu)(125);
 REG(0x40006414u)=0;
 if(REG(0x4000641cu)!=0x003c0007u || (REG(0x40006404u)&1u)) stop();
 STOCK_VOID(0x08002c50u)();
 can_io io={mmread,mmwrite,(void *)0x40006400u};
 can_tx tx={.io=&io};
 REG(0xe000e014u)=0xffffffu;
 REG(0xe000e018u)=0;
 REG(0xe000e010u)=5;
 uint32_t now=0,cycles=0,previous=REG(0xe000e018u),sample_due=0,due=0,started=0;
 uint16_t samples[2]={0xffffu,0xffffu};
 bool adc_ok=true,group=false;
 unsigned index=0;
 uint8_t data[4][8];
 const uint16_t ids[]={0x28f,0x290,0x291,0x292};
 for(;;) {
  uint32_t current=REG(0xe000e018u);
  cycles+=(previous-current)&0xffffffu;
  previous=current; now+=cycles/36000u; cycles%=36000u;
  if(REG(0x4000640cu)&3u) REG(0x4000640cu)=32u;
  if(adc_ok && (int32_t)(now-sample_due)>=0) {
   sample_due=now+10;
   if(!adc_read(4,&samples[0]) || !adc_read(10,&samples[1])) {
    samples[0]=samples[1]=0xffffu;
    adc_ok=false; /* Fail visible, keep display running, no stale ADC. */
   }
  }
  if(!group && (int32_t)(now-due)>=0) {
   make_group(data,samples[0],samples[1],now,reset);
   group=true; index=0; started=now; due=now+212;
  }
  if(group) {
   if(mtf_can_send(&tx,ids[index],data[index],8,now)) {
    if(++index==4) group=false;
   } else if((uint32_t)(now-started)>=80u) {
    group=false;
    if(tx.pending && !tx.aborting) { io.write(io.ctx,8,0x80u); tx.aborting=true; }
   }
  }
 }
}
#endif
