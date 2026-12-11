#include <assert.h>
#include <stdio.h>
#include "bk_uart_candidate.h"
static int decode(const uint8_t *p,size_t n,uint8_t cmd){
 const uint8_t lengths[]={8,8,2,8,3,8,8,4,7};
 if(n!=17||p[0]!=0xfc||p[1]!=16||p[2]!=cmd||p[3]!=0x42||p[4]!=0x4b||p[5]!=1)return 0;
 unsigned slot=p[6]&127;if(slot>=9)return 0;
 for(unsigned i=lengths[slot];i<8;i++)if(p[8+i])return 0;
 uint8_t sum=0;for(unsigned i=1;i<16;i++)sum+=p[i];return sum==p[16];
}
int main(void){
 const unsigned lengths[]={8,8,2,8,3,8,8,4,7};
 uint8_t p[17],d[8];unsigned checks=0;
 for(unsigned slot=0;slot<9;slot++)for(unsigned seq=0;seq<256;seq++)for(unsigned fresh=0;fresh<2;fresh++){
 for(unsigned i=0;i<8;i++)d[i]=(uint8_t)(seq+i*37);
 assert(bk_encode_sample(p,sizeof p,0xde,slot,seq,d,lengths[slot],fresh)==17);
 assert(decode(p,17,0xde));checks+=2;
 for(unsigned i=0;i<17;i++){p[i]^=1;assert(!decode(p,17,0xde));p[i]^=1;checks++;}
 }
 assert(!bk_encode_sample(p,16,0xde,0,0,d,8,1));
 assert(!bk_encode_sample(p,17,0xde,9,0,d,8,1));
 printf("checks=%u wire_bytes=17 queue_bytes=18\n",checks+2);
}
