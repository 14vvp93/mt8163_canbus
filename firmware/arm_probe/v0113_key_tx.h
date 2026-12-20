#ifndef V0113_KEY_TX_H
#define V0113_KEY_TX_H
#include "v0113_key_overlay.h"
#include "v0113_key_control.h"
typedef int (*N12CanEnqueue)(const uint8_t *);
static inline int n12_info_tx(const uint8_t *record,int qualified,int pulse,N12CanEnqueue enqueue){
 if(!record || !enqueue)return 0;
 if(!qualified || !pulse)return enqueue(record);
 uint8_t copy[20];
 for(unsigned i=0;i<20;i++)copy[i]=record[i];
 if(!n12_info_overlay(copy,20,qualified,pulse))return enqueue(record);
 return enqueue(copy);
}
static inline int n12_info_control_tx(N12KeyControl *keys,const uint8_t *record,int qualified,uint32_t now,N12CanEnqueue enqueue){
 int result=n12_info_tx(record,qualified,keys->pulse,enqueue);
 if(qualified && result==1 && n12_info_base_low(record,20))
  n12_key_control_delivery(keys,now);
 return result;
}
#endif
