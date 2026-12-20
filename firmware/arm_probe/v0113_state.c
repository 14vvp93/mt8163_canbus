#include "v0113_state.h"
#include "bk_uart_scheduler.h"

volatile uint32_t n12_v0113_ticks;
static N12FirstUpdate observer;
static BkTx tx;
static uint16_t last_fresh;
static uint8_t active;

static void reset_report(void){
 tx=(BkTx){0};
 last_fresh=0;
}
void n12_v0113_stop(void){
 active=0;
 n12_first_reset(&observer);
 reset_report();
}
void n12_v0113_start(void){
 n12_v0113_stop();
 (void)n12_first_service(&observer,n12_v0113_ticks);
 active=1;
}
N12FirstUpdate *n12_v0113_context(uint32_t *now){
 if(!active||!now)return NULL;
 *now=n12_v0113_ticks;
 if(observer.clock_valid&&(uint32_t)(*now-observer.clock)>UINT32_MAX/2u){
  n12_v0113_stop();
  return NULL;
 }
 return &observer;
}
int n12_v0113_service(void){
 uint32_t now;
 N12FirstUpdate *s=n12_v0113_context(&now);
 return s&&n12_first_service(s,now);
}

/* Same nine raw groups and existing BK v1 framing, no duplicated data cache.
 * Report pending expirations even if the UART was busy at the transition. */
int n12_v0113_report(const uint32_t limits[9],unsigned used,int negotiated,
                     uint8_t cmd,N12V0113Enqueue enqueue,void *user){
 static const uint8_t offsets[]={0,8,16,18,26,29,37,45,49};
 static const uint8_t lengths[]={8,8,2,8,3,8,8,4,7};
 const uint8_t zero[8]={0};
 uint8_t packet[BK_WIRE_SIZE];
 uint32_t now;
 uint16_t fresh;
 N12FirstUpdate *s=n12_v0113_context(&now);
 if(!s||!n12_first_service(s,now))return 0;
 if(!negotiated){reset_report();return 0;}
 if(!enqueue||!bk_fresh_mask(&s->vehicle,now,limits,&fresh))return 0;
 tx.pending|=fresh^(last_fresh);
 tx.pending|=fresh;
 last_fresh=fresh;
 if(tx.started&&(uint32_t)(now-tx.last)<200u)return 0;
 int slot=bk_tx_pick(&tx,now,used,1);
 if(slot<0)return 0;
 int valid=!!(fresh&(1u<<slot));
 const uint8_t *bytes=valid?s->vehicle.raw.data+offsets[slot]:zero;
 if(!bk_encode_sample(packet,sizeof packet,cmd,(uint8_t)slot,tx.sequence,
                      bytes,lengths[slot],valid))return 0;
 if(!enqueue(user,packet,sizeof packet))return 0;
 bk_tx_commit(&tx,(unsigned)slot,now);
 return 1;
}

int n12_v0113_foreground(int qualified,const N12V0113TxView *view,
                        const uint32_t limits[9],int negotiated,uint8_t cmd,
                        N12V0113Enqueue enqueue,void *user){
 if(!qualified){n12_v0113_stop();return 0;}
 if(!view||view->backing!=0x20001008u||view->capacity!=256u||
    view->read>=view->capacity||view->write>=view->capacity){
  n12_v0113_stop();
  return 0;
 }
 /* Only equality matters: stock packets always win, including wrapped queues. */
 return n12_v0113_report(limits,view->read!=view->write,negotiated,cmd,enqueue,user);
}
