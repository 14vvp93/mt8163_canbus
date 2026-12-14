#ifndef N12_LOCAL_PAGE_H
#define N12_LOCAL_PAGE_H
#include "bk_integrated.h"
/* Independent local numerical source selection, not receiver page evidence.
 * No renderer, CAN output, gesture dispatch or reset authorization. */
typedef struct {uint8_t mode;} N12LocalPage;
typedef struct {uint16_t raw;uint8_t mode,unit,special;} N12LocalNumber;
static inline int n12_local_select(N12LocalPage *p,unsigned mode){
 if(!p||mode>4)return 0;
 p->mode=(uint8_t)mode;return 1;
}
static inline int n12_local_move(N12LocalPage *p,int direction){
 if(!p||p->mode>4||(direction!=1&&direction!=-1))return 0;
 p->mode=(uint8_t)((p->mode+(direction==1?1u:4u))%5u);return 1;
}
/* Mode zero (clock) has a different source and is deliberately excluded.
 * Thresholds are renderer branches, not physical validity or calibrated units. */
static inline int n12_local_number(const N12LocalPage *p,const BkState *s,uint32_t now,uint32_t limit,N12LocalNumber *out){
 if(!p||!s||!out||p->mode<1||p->mode>4||limit>UINT32_MAX/2u||
    !(s->raw.valid&32u)||!bk_fresh(&s->age,5,now,limit))return 0;
 BkTrip t=bk_trip(s->raw.data+29);
 N12LocalNumber n={0};n.mode=p->mode;
 switch(p->mode){
 case 1:n.raw=t.current;n.special=n.raw>=10000;break;
 case 2:n.raw=t.average;n.special=n.raw>=10000;break;
 case 3:n.raw=t.range;n.special=n.raw>=2000;break;
 case 4:n.raw=t.speed;n.unit=t.unit;n.special=n.raw>=253;break;
 }
 *out=n;return 1;
}
#endif
