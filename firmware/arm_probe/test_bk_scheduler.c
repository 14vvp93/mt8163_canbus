#include <assert.h>
#include <stdio.h>
#include "bk_uart_scheduler.h"
int main(void){
 BkTx s={0};unsigned checks=0;
 for(unsigned i=0;i<9;i++)bk_tx_dirty(&s,i);
 assert(bk_tx_pick(&s,0,0,0)==-1);
 for(unsigned used=1;used<256;used++){assert(bk_tx_pick(&s,0,used,1)==-1);checks++;}
 uint32_t now=UINT32_MAX-50;
 for(unsigned i=0;i<9;i++){
 assert(bk_tx_pick(&s,now,0,1)==(int)i);
 assert(bk_tx_pick(&s,now,0,1)==(int)i);
 bk_tx_commit(&s,i,now);
 for(unsigned dt=0;dt<100;dt++){assert(bk_tx_pick(&s,now+dt,0,1)==-1);checks++;}
 now+=100;checks+=2;
 }
 assert(!s.pending&&s.sequence==9);
 assert(bk_tx_pick(&s,now,0,1)==-1);
 bk_tx_dirty(&s,0);bk_tx_dirty(&s,0);
 assert(s.pending==1);
 printf("checks=%u scheduler_bytes=%zu\n",checks+4,sizeof s);
}
