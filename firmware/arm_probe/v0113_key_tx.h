#ifndef V0113_KEY_TX_H
#define V0113_KEY_TX_H
#include "v0113_key_overlay.h"
typedef int (*N12CanEnqueue)(const uint8_t *);
static inline int n12_info_tx(const uint8_t *record,int qualified,int pulse,N12CanEnqueue enqueue){
 if(!record || !enqueue)return 0;
 if(!qualified || !pulse)return enqueue(record);
 uint8_t copy[20];
 for(unsigned i=0;i<20;i++)copy[i]=record[i];
 if(!n12_info_overlay(copy,20,qualified,pulse))return enqueue(record);
 return enqueue(copy);
}
#endif
