#include "v0113_state.h"
#include <stddef.h>
_Static_assert(offsetof(N12V0113TxView, read)==4,"read");
_Static_assert(offsetof(N12V0113TxView, write)==6,"write");
_Static_assert(offsetof(N12V0113TxView, capacity)==8,"capacity");
/* Candidate ABI, not called by installed firmware. Single foreground owner only. */
extern int n12_v0113_stock_enqueue(volatile N12V0113TxView *,const uint8_t *,unsigned);
static int enqueue(void *user,const uint8_t *data,size_t n){
 volatile N12V0113TxView *q=user;
 if(n!=BK_WIRE_SIZE || q->backing!=0x20001008u ||
    q->capacity!=256u || q->read>=256u || q->read!=q->write)return 0;
 return n12_v0113_stock_enqueue(q,data,(unsigned)n)==1;
}
int n12_v0113_uart_trial(int qualified,const uint32_t limits[9],int negotiated,uint8_t cmd){
 volatile N12V0113TxView *q=(volatile N12V0113TxView *)0x20000CFCu;
 if(!qualified){n12_v0113_stop();return 0;}
 N12V0113TxView view={q->backing,q->read,q->write,q->capacity};
 return n12_v0113_foreground(qualified,&view,limits,negotiated,cmd,enqueue,(void *)q);
}
