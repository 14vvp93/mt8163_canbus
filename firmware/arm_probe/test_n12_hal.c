#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "n12_hal_io.h"
#include "bk_transport.c"
int main(void){
 unsigned count=0;
 N12GpioPlan p={0xffffffff,0xffffffff,0xffffffff,0xffffffff,0xffffffff,0xffffffff,0xffffffff};
 n12_core_pins(&p);

 /* Check each pin independently, including untouched fields. */
 for(unsigned i=0;i<16;i++){
  unsigned mode=i==9||i==10||i==12?2:i==11?0:3;
  unsigned pull=i==9?0:i>=10&&i<=12?1:3;
  unsigned af=i==9||i==10?4:i==11||i==12?1:15;
  assert(((p.mode>>(2*i))&3)==mode);
  assert(((p.pull>>(2*i))&3)==pull);
  assert((((i<8?p.af_low:p.af_high)>>(4*(i&7)))&15)==af);
  count++;
 }
 assert(N12_PCLK1_HZ/(8*18)==125000);
 assert(N12_PCLK2_HZ/N12_UART_BRR==19200);
 assert(N12_TIMER_HZ/((N12_TIM_PSC+1)*(N12_TIM_ARR+1))==1000);
 assert(n12_can_timing(1)==0x803c0007u);
 uint8_t r[20],b;
 for(unsigned id=0;id<2048;id++)for(unsigned dlc=0;dlc<16;dlc++)for(unsigned flags=0;flags<8;flags++){
  memset(r,0xaa,sizeof r);
  int ok=n12_can_record((id<<21)|flags,dlc|0x5a00,0x04030201,0x08070605,r);
  assert(ok==(dlc<=8&&!(flags&6)));
  if(ok){assert((r[0]|(r[1]<<8))==(int)id);assert(r[10]==dlc&&r[19]==0x5a);
   for(unsigned i=0;i<8;i++)assert(r[11+i]==(i<dlc?i+1:0));}
  else for(unsigned i=0;i<20;i++)assert(r[i]==0xaa);
  count++;
 }
 for(unsigned s=0;s<256;s++){
  b=0;assert(n12_uart_rx(s,0x1ab,&b)==(!!(s&32)&&!(s&15)));
  assert(b==((s&32)&&!(s&15)?0xab:0));
  assert(n12_uart_tx_ready(s)==!!(s&128));
  assert(n12_tick(UINT32_MAX,s)==((s&1)?0:UINT32_MAX));count++;
 }
 BkTransport t;bk_transport_reset(&t);
 assert(n12_can_record(0x201u<<21,8,0x00000412,0x00001027,r));
 assert(bk_transport_rx(&t,r,20,100));
 BkFields v;compact_decode(&t.state.raw,&v);
 assert(v.rpm_raw==0x1204&&v.speed_centi_kmh==10000);
 printf("N12 HAL adapter: %u cases passed; integration OK\n",count);
 return 0;
}
