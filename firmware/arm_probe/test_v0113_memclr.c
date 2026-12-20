#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdalign.h>
void __aeabi_memclr(void *,size_t);
void __aeabi_memclr4(void *,size_t);
int main(void){
 alignas(4) uint8_t buf[80];
 for(unsigned off=0;off<8;off++)for(unsigned n=0;n<=64;n++){
  for(unsigned i=0;i<sizeof buf;i++)buf[i]=0xa5;
  __aeabi_memclr(buf+off,n);
  for(unsigned i=0;i<sizeof buf;i++)assert(buf[i]==((i>=off&&i<off+n)?0:0xa5));
  if(off%4==0){
   for(unsigned i=0;i<sizeof buf;i++)buf[i]=0xa5;
   __aeabi_memclr4(buf+off,n);
   for(unsigned i=0;i<sizeof buf;i++)assert(buf[i]==((i>=off&&i<off+n)?0:0xa5));
  }
 }
 puts("V0113 memclr: arbitrary and aligned spans preserve surrounding bytes");
}
