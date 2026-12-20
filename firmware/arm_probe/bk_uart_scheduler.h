#ifndef BK_UART_SCHEDULER_H
#define BK_UART_SCHEDULER_H
#include "bk_uart_candidate.h"
typedef struct {uint32_t last;uint16_t pending;uint8_t cursor,sequence,started,priority_last;} BkTx;
static inline void bk_tx_dirty(BkTx *s,unsigned slot){
 if(slot<9)s->pending|=(uint16_t)(1u<<slot);
}
/* Call only from the sole queue owner. Stock traffic wins.
 * Caller commits only after successful enqueue. */
static inline int bk_tx_pick(const BkTx *s,uint32_t now,unsigned used,int negotiated){
 if(!negotiated||used!=0||(s->started&&(uint32_t)(now-s->last)<100))return -1;
 if((s->pending&1u)&&(!s->priority_last||!(s->pending&0x1feu)))return 0;
 for(unsigned i=0;i<9;i++){
 unsigned slot=(s->cursor+i)%9;
 if(slot!=0&&(s->pending&(1u<<slot)))return (int)slot;
 }
 return -1;
}
static inline void bk_tx_commit(BkTx *s,unsigned slot,uint32_t now){
 if(slot>=9)return;
 s->pending&=(uint16_t)~(1u<<slot);
 /* Priority motion packets must not reset the round-robin cursor. */
 if(slot!=0)s->cursor=(uint8_t)((slot+1)%9);
 s->priority_last=(slot==0);
 s->last=now;s->started=1;s->sequence++;
}
#endif
