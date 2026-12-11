#include <stdio.h>
#include "n12_protocol.h"
static void emit(const N12Frame *f){
 uint8_t wire[N12_WIRE_MAX];unsigned n=n12_encode(f,wire);
 for(unsigned i=0;i<n;i++)printf("%02x",wire[i]);
 puts("");
}
int main(void){
 N12Session s={0};N12Frame request={.type=N12_HELLO},f;
 if(!n12_hello_prepare(&s,&request,100,&f))return 1;
 emit(&f);n12_hello_commit(&s);
 f=(N12Frame){.type=N12_TELEMETRY,.seq=s.next_seq++,.len=15};
 n12_put32(f.data,100);f.data[4]=1;f.data[5]=2;f.data[6]=8;
 f.data[11]=0x13;f.data[12]=0x88;emit(&f);
 f=(N12Frame){.type=N12_DIAGNOSTICS,.seq=s.next_seq++,.len=16};
 n12_put32(f.data,100);n12_put32(f.data+4,1);n12_put32(f.data+8,2);n12_put32(f.data+12,3);emit(&f);
 for(unsigned len=0;len<=48;len++)for(unsigned k=0;k<256;k++){
  f=(N12Frame){.type=(uint8_t)k,.seq=(uint16_t)(k*257),.len=(uint8_t)len};
  for(unsigned i=0;i<len;i++)f.data[i]=(uint8_t)(k+i);
  emit(&f);
 }
 return 0;
}
