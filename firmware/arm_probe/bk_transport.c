#include "bk_integrated.c"
#include "bk_uart_scheduler.h"
typedef struct { BkState state; BkTx tx; uint16_t fresh; } BkTransport;
static const uint8_t offsets[]={0,8,16,18,26,29,37,45,49};
static const uint8_t lengths[]={8,8,2,8,3,8,8,4,7};
void bk_transport_reset(BkTransport *s){bk_reset(&s->state);s->tx=(BkTx){0};s->fresh=0;}
int bk_transport_rx(BkTransport *s,const uint8_t *r,size_t n,uint32_t now){
 if(!s||!r||n!=20)return 0;
 unsigned slot;
 switch(r[0]|((unsigned)r[1]<<8)){
 case 0x201:slot=0;break;case 0x420:slot=1;break;
 case 0x265:slot=2;break;case 0x433:slot=3;break;
 case 0x285:slot=4;break;case 0x400:slot=5;break;
 case 0x460:slot=6;break;case 0x2a0:slot=7;break;
 case 0x295:slot=8;break;default:return 0;
 }
 if((s->state.age.seen&(1u<<slot))&&(uint32_t)(now-s->state.age.last[slot])>UINT32_MAX/2u)return 0;
 int changed=!(s->state.raw.valid&(1u<<slot));
 for(unsigned j=0;j<lengths[slot]&&!changed;j++)
  changed=s->state.raw.data[offsets[slot]+j]!=r[11+j];
 if(!bk_observe(&s->state,r,n,now))return 0;
 if(changed)bk_tx_dirty(&s->tx,slot);
 return 1;
}
/* Called by sole queue owner. Limits are supplied by caller, not calibrated here. */
int bk_transport_prepare(BkTransport *s,uint32_t now,const uint32_t limits[9],unsigned used,int enabled,uint8_t cmd,uint8_t out[17]){
 uint16_t fresh=0;
 if(!s||!limits||!out)return -1;
 if(!bk_fresh_mask(&s->state,now,limits,&fresh))return -1;
 bk_age_expire(&s->state.age,now);
 s->tx.pending|=fresh^s->fresh;s->fresh=fresh;
 int slot=bk_tx_pick(&s->tx,now,used,enabled);
 if(slot<0)return -1;
 if(!bk_encode_sample(out,17,cmd,(uint8_t)slot,s->tx.sequence,s->state.raw.data+offsets[slot],lengths[slot],!!(fresh&(1u<<slot))))return -1;
 return slot;
}
void bk_transport_commit(BkTransport *s,unsigned slot,uint32_t now){bk_tx_commit(&s->tx,slot,now);}

/* Invoke on explicit new negotiated session, not every scheduler tick. */
void bk_transport_resync(BkTransport *s){
 s->tx.pending|=s->state.raw.valid;
 s->tx.sequence=0;
}
