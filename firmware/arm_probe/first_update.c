#include "first_update.h"

unsigned n12_first_abi(void){return N12_FIRST_ABI;}

void n12_first_reset(N12FirstUpdate *s){
 if(!s)return;
 bk_reset(&s->vehicle);
 s->body=(BkBodySources){0};
 s->clock=0;
 s->clock_valid=0;
}

int n12_first_service(N12FirstUpdate *s,uint32_t now){
 if(!s)return 0;
 if(s->clock_valid&&(uint32_t)(now-s->clock)>UINT32_MAX/2u){
  /* A clock discontinuity invalidates everything; discard this event. */
  n12_first_reset(s);
  return 0;
 }
 s->clock=now;
 s->clock_valid=1;
 bk_age_expire(&s->vehicle.age,now);
 bk_body_expire(&s->body,now);
 return 1;
}

int n12_first_observe(N12FirstUpdate *s,const uint8_t *record,size_t size,uint32_t now){
 if(!s||!record||size!=20u||record[2]||record[3]||record[8]||record[9])return 0;
 if(!n12_first_service(s,now))return 0;
 unsigned id=record[0]|((unsigned)record[1]<<8),dlc=record[10];
 int accepted=bk_observe(&s->vehicle,record,size,now);
 int body=bk_body_observe(&s->body,id,record+11,dlc,now);
 return accepted||body;
}

int n12_first_read(N12FirstUpdate *s,uint32_t now,const uint32_t limits[9],
                  uint32_t limit43e,N12FirstSnapshot *out){
 if(!s||!out||!limits||limit43e>UINT32_MAX/2u)return 0;
 for(unsigned i=0;i<9;i++)if(limits[i]>UINT32_MAX/2u)return 0;
 if(!n12_first_service(s,now)){*out=(N12FirstSnapshot){0};return 0;}
 return bk_snapshot(&s->vehicle,now,limits,&out->vehicle)&&
        bk_raw_signals(&s->vehicle,now,limits,&out->raw)&&
        bk_body_evidence(&s->body,now,limits[3],limit43e,&out->body);
}
