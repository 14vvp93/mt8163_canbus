/* V100 functional foreground with stock hardware startup and watchdog service. */
#include "runtime.c"

#define REG(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define STOCK_VOID(a) ((void (*)(void))(uintptr_t)((a)|1u))
#define STOCK_ARG(a) ((void (*)(uint32_t))(uintptr_t)((a)|1u))
#define ADC 0x40020800u
#define UART 0x40013800u
#ifndef MTF_VERSION
#define MTF_VERSION "0.0.6"
#endif
/* Polled UART: version query and stock IAP entry. */
typedef struct { unsigned rx,tx,iap,diag; uint32_t last; } version_state;
typedef struct { uint32_t count,changes,last,period; uint8_t len,data[8]; } rx_stat;
/* Fixed-width hex snapshot: count, changes, last, period, DLC, payload. */
static unsigned diag_char(const volatile rx_stat *s,unsigned pos)
{
 static const char hex[]="0123456789ABCDEF";
 if(pos==50) return '\n';
 uint32_t v;
 if(pos<32) {
  switch(pos/8) { case 0:v=s->count;break; case 1:v=s->changes;break; case 2:v=s->last;break; default:v=s->period; }
  return hex[(v>>(4*(7-pos%8)))&15u];
 }
 if(pos<34) v=s->len; else v=s->data[(pos-34)/2];
 return hex[(v>>(4*(1-pos%2)))&15u];
}
/* Pure recognizer, shared by target and host regression. */
static bool iap_byte(version_state *v,unsigned ch,uint32_t now)
{
 static const unsigned char entry[]={0xd9,0x46,0x8c,0xee};
 if(v->iap && now-v->last>100u) v->iap=0;
 v->last=now;
 if(ch==entry[v->iap]) {
  if(++v->iap==sizeof(entry)) { v->iap=0; return true; }
 } else v->iap=ch==entry[0]?1:0;
 return false;
}
#ifdef MTF_IAP_TEST
#include <assert.h>
int main(void)
{
 version_state v={0};
 assert(!iap_byte(&v,0xd9,0));
 assert(!iap_byte(&v,0x46,1));
 assert(!iap_byte(&v,0x8c,2));
 assert(iap_byte(&v,0xee,3));
 assert(!iap_byte(&v,0xd9,4));
 assert(!iap_byte(&v,0x46,105));
 assert(!iap_byte(&v,0x8c,106));
 assert(!iap_byte(&v,0xee,107));
 assert(!iap_byte(&v,0xd9,108));
 assert(!iap_byte(&v,0xd9,109));
 assert(!iap_byte(&v,0x46,110));
 assert(!iap_byte(&v,0x8c,111));
 assert(iap_byte(&v,0xee,112));
 rx_stat s={.count=0x12345678,.len=8,.data={0xab}};
 assert(diag_char(&s,0)=='1' && diag_char(&s,7)=='8');
 assert(diag_char(&s,33)=='8' && diag_char(&s,34)=='A' && diag_char(&s,35)=='B');
 assert(diag_char(&s,50)==10);
 return 0;
}
#else
static void stop(void);
static void version_step(version_state *v,uint32_t now,const volatile rx_stat *monitor)
{
 static const char query[]="!N12VER?";
 static const char reply[]="!N12VER=" MTF_VERSION "\n";
 if((v->rx||v->iap) && now-v->last>100u) v->rx=v->iap=0;
 uint32_t flags=REG(UART);
 if(flags&0x2fu){
  unsigned ch=REG(UART+4)&255u;
  v->diag=0;
  if(flags&15u) v->rx=v->iap=0;
  else {
   if(iap_byte(v,ch,now)) { STOCK_VOID(0x080036d8u)(); stop(); }
  }
  if(!(flags&15u) && v->rx==1 && ch=='D') { v->rx=8; v->last=now; }
  else if(!(flags&15u) && v->rx==8 && ch>='0' && ch<='5') { v->rx=0; if(!v->tx) v->diag=1+51*(ch-'0'); }
  else if(v->rx<sizeof(query)-1 && !(flags&15u) && ch==(unsigned)query[v->rx]){
   v->last=now;
   if(++v->rx==sizeof(query)-1){v->rx=0;if(!v->tx)v->tx=1;}
  }else v->rx=(!(flags&15u) && ch=='!')?1:0;
 }
 if(v->tx && (flags&0x80u)){
  REG(UART+4)=(unsigned)reply[v->tx-1];
  if(++v->tx==sizeof(reply))v->tx=0;
 } else if(v->diag && (flags&0x80u)) {
  unsigned p=v->diag-1;
  REG(UART+4)=diag_char(&monitor[p/51],p%51);
  if(p%51==50) v->diag=0; else ++v->diag;
 }
}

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
 const bool can_ready=(REG(0x40021004u)&0x003f07fcu)==0x0007040cu &&
    REG(0x4000641cu)==0x003c0007u && !(REG(0x40006404u)&1u);
 /* Nothing is stored outside original RAM; working state is on stock stack. */
 version_state version={0};
 mtf_runtime runtime={0};
 volatile rx_stat monitor[6]={0};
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
  /* Observe accepted standard data frames without changing stock filters. */
  if(can_ready) {
   uint16_t id; uint8_t len,data[8];
   if(mtf_can_receive(&can,&id,&len,data)) {
    static const uint16_t ids[]={0x401,0x433,0x501,0x511,0x3f0,0x50c};
    for(unsigned i=0;i<6;i++) if(id==ids[i]) {
     volatile rx_stat *s=&monitor[i];
     bool changed=s->len!=len;
     for(unsigned j=0;j<8;j++) if(s->data[j]!=data[j]) changed=true;
     if(s->count) { s->period=now-s->last; if(changed) s->changes++; }
     s->count++; s->last=now; s->len=len;
     for(unsigned j=0;j<8;j++) s->data[j]=data[j];
     break;
    }
   }
  }
  if((int32_t)(now-wd_due)>=0) { wd_due=now+10; watchdog_service(); }
  version_step(&version,now,monitor);
  /* At 19200 baud a byte arrives every ~521 us. Do not enter ADC/CAN
   * service while an IAP or version request is being received. */
  if(version.iap || version.rx || version.tx) continue;
  if(can_ready) mtf_runtime_step(&runtime,now,read_keys,0);
 }
}

#endif
