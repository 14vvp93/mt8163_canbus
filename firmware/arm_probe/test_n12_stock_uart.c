#include "n12_stock_uart.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void golden(uint8_t mode,uint8_t flag,uint8_t type,const uint8_t *expected,unsigned size){
 const uint8_t payload[]={0x01,0xfe};uint8_t out[64];
 assert(n12_stock_uart_encode(mode,flag,type,payload,2,out,sizeof out)==size);
 assert(!memcmp(out,expected,size));
 assert(n12_stock_uart_validate(mode,flag,type,out,size));
}
int main(void){
 golden(1,0,0x12,(const uint8_t[]){0x2e,0x12,2,1,0xfe,0xec},6);
 golden(2,0,0x12,(const uint8_t[]){0xfc,5,0x12,1,0xfe,0x16},6);
 golden(2,1,0x12,(const uint8_t[]){0xfd,5,0x12,1,0xfe,0x16},6);
 golden(2,0,0x31,(const uint8_t[]){0xfd,5,0x31,1,0xfe,0x35},6);
 golden(2,0,0x28,(const uint8_t[]){0xfd,1,0xfe,0xff},4);
 golden(2,1,0x28,(const uint8_t[]){0xfd,5,0x28,1,0xfe,0x2c},6);
 uint8_t data[61],out[65],saved[65];unsigned count=0;
 for(unsigned i=0;i<sizeof data;i++)data[i]=(uint8_t)(i*17+251);
 for(unsigned mode=1;mode<=2;mode++)for(unsigned flag=0;flag<2;flag++)
 for(unsigned type=0;type<256;type++)for(unsigned n=0;n<=60;n++){
  memset(out,0xa5,sizeof out);
  unsigned size=n12_stock_uart_encode(mode,flag,type,data,n,out,64);
  assert(size==n+((mode==2&&!flag&&type==0x28)?2u:4u));
  assert(out[size]==0xa5);
  assert(n12_stock_uart_validate(mode,flag,type,out,size));
  out[size-1]^=1;
  assert(!n12_stock_uart_validate(mode,flag,type,out,size));
  memcpy(saved,out,sizeof out);
  assert(!n12_stock_uart_encode(mode,flag,type,data,n,out,size-1));
  assert(!memcmp(saved,out,sizeof out));count++;
 }
 assert(!n12_stock_uart_encode(0,0,0,data,1,out,64));
 assert(!n12_stock_uart_encode(3,0,0,data,1,out,64));
 assert(!n12_stock_uart_encode(1,0,0,data,61,out,64));
 assert(!n12_stock_uart_encode(1,0,0,0,1,out,64));
 assert(!n12_stock_uart_encode(1,0,0,data,1,0,64));
 assert(!n12_stock_uart_validate(1,0,0,0,4));
 assert(!n12_stock_uart_validate(1,0,0,out,65));
 printf("Stock UART framing: %u bounded cases and six golden frames\n",count);
 return 0;
}
