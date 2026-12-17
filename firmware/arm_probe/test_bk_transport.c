#include <assert.h>
#include <stdio.h>
#include "bk_transport.c"
int main(void){
 BkTransport s;bk_transport_reset(&s);
 uint32_t ttl[9]={500,500,500,500,500,500,500,500,500};
 uint8_t r[20]={1,2},out[17];r[10]=8;
 assert(bk_transport_rx(&s,r,20,0));
 assert(bk_transport_prepare(&s,0,ttl,1,1,0xde,out)==-1);
 assert(bk_transport_prepare(&s,0,ttl,0,0,0xde,out)==-1);
 assert(bk_transport_prepare(&s,0,ttl,0,1,0xde,out)==0);
 assert(out[6]==128);
 bk_transport_commit(&s,0,0);
 assert(bk_transport_rx(&s,r,20,100));
 assert(bk_transport_prepare(&s,100,ttl,0,1,0xde,out)==-1);
 assert(bk_transport_prepare(&s,601,ttl,0,1,0xde,out)==0);
 assert(out[6]==0);
 bk_transport_commit(&s,0,601);
 assert(bk_transport_rx(&s,r,20,700));
 assert(bk_transport_prepare(&s,701,ttl,0,1,0xde,out)==0);
 assert(out[6]==128);
 bk_transport_commit(&s,0,701);
 bk_transport_resync(&s);
 assert(bk_transport_prepare(&s,801,ttl,0,1,0xde,out)==0);
 assert(out[7]==0);
 bk_transport_commit(&s,0,801);
 for(unsigned i=0;i<9;i++)bk_tx_dirty(&s.tx,i);
 unsigned seen=0;
 for(unsigned i=0;i<18;i++){
 bk_tx_dirty(&s.tx,0);
 int slot=bk_tx_pick(&s.tx,901+100*i,0,1);
 assert(slot>=0);seen|=1u<<slot;
 bk_tx_commit(&s.tx,(unsigned)slot,901+100*i);
 }
 assert(seen==511);
 /* A stale sample cannot become fresh after timer wrap, including while
  * negotiation is closed. Old arrival must not overwrite fresh evidence. */
 bk_transport_reset(&s);
 assert(bk_transport_rx(&s,r,20,10));
 r[11]=0x55;
 assert(!bk_transport_rx(&s,r,20,9)&&s.state.raw.data[0]==0);
 assert(bk_transport_prepare(&s,10,ttl,0,1,0xde,out)==0&&out[6]==128);
 bk_transport_commit(&s,0,10);
 assert(bk_transport_prepare(&s,10+UINT32_MAX/2u,ttl,0,0,0xde,out)==-1);
 assert(bk_transport_prepare(&s,10+UINT32_MAX/2u+1u,ttl,0,0,0xde,out)==-1);
 assert(!s.state.age.seen);
 assert(bk_transport_prepare(&s,9,ttl,0,0,0xde,out)==-1);
 assert(bk_transport_prepare(&s,110,ttl,0,1,0xde,out)==0&&out[6]==0);
 bk_transport_commit(&s,0,110);
 assert(bk_transport_rx(&s,r,20,210));
 assert(bk_transport_prepare(&s,210,ttl,0,1,0xde,out)==0&&out[6]==128&&out[8]==0x55);
 printf("transport regression passed; state=%zu bytes\n",sizeof s);
}
