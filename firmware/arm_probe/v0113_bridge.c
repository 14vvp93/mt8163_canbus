#include "v0113_state.h"

static uint32_t last401;
static uint8_t seen401;
int n12_v0113_info_fresh(void){
 if(seen401 && (uint32_t)(n12_v0113_ticks-last401)>=2000u)seen401=0;
 return seen401;
}

int n12_v0113_radio_fresh(void){
 return seen401 && (uint32_t)(n12_v0113_ticks-last401)<500u;
}

void n12_v0113_observe_record(const uint8_t *record){
 if(!record)return;
 /* Independent from UART session; only valid standard data frame 401. */
 if(record[0]==1 && record[1]==4 && !record[2] && !record[3] &&
    !record[8] && !record[9] && record[10]>0 && record[10]<=8){
  last401=n12_v0113_ticks;seen401=1;
 }
 uint32_t now=0;
 N12FirstUpdate *state=n12_v0113_context(&now);
 if(state)(void)n12_first_observe(state,record,20u,now);
}
