#ifndef BK_UART_CANDIDATE_H
#define BK_UART_CANDIDATE_H
#include <stdint.h>
#include <stddef.h>
/* Test namespace only; no production command allocated. */
enum { BK_WIRE_SIZE=17, BK_QUEUE_SIZE=18 };
static inline size_t bk_encode_payload(uint8_t *out,size_t cap,uint8_t cmd,
 uint8_t slot,uint8_t sequence,const uint8_t *data,unsigned dlc,int fresh) {
 if(cap<BK_WIRE_SIZE||dlc>8)return 0;
 out[0]=0xfc;out[1]=16;out[2]=cmd;out[3]=0x42;out[4]=0x4b;
 out[5]=1;out[6]=(uint8_t)(slot|(fresh?0x80:0));out[7]=sequence;
 for(unsigned i=0;i<8;i++)out[8+i]=i<dlc?data[i]:0;
 uint8_t sum=0;for(unsigned i=1;i<16;i++)sum+=out[i];out[16]=sum;
 return BK_WIRE_SIZE;
}
static inline size_t bk_encode_sample(uint8_t *out,size_t cap,uint8_t cmd,
 uint8_t slot,uint8_t sequence,const uint8_t *data,unsigned dlc,int fresh) {
 static const uint8_t lengths[]={8,8,2,8,3,8,8,4,7};
 if(slot>=9||dlc!=lengths[slot])return 0;
 return bk_encode_payload(out,cap,cmd,slot,sequence,data,dlc,fresh);
}
static inline size_t bk_encode_diag(uint8_t *out,size_t cap,uint8_t slot,const uint8_t data[8]) {
 if(slot<9||slot>=15)return 0;
 return bk_encode_payload(out,cap,0xb1,slot,0,data,8,1);
}
#endif
