#include "v0113_bridge.h"

void n12_v0113_observe_record(const uint8_t *record){
 if(!record)return;
 uint32_t now=0;
 N12FirstUpdate *state=n12_v0113_context(&now);
 if(state)(void)n12_first_observe(state,record,20u,now);
}
