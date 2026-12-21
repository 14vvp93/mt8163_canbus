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
/* Overlay only the stock text payload, preserving metadata and current base. */
static inline int n12_trip_text_tx(const uint8_t *record,int active,N12CanEnqueue enqueue){
 if(!record || !enqueue)return 0;
 if(!active || (record[0]!=0x90 && record[0]!=0x91) || record[1]!=2 ||
    record[8]!=8 || record[9] || record[10])return enqueue(record);
 for(unsigned i=2;i<8;i++)if(record[i])return enqueue(record);
 if(record[11]!=(record[0]==0x90?0xc0:0x87))return enqueue(record);
 uint8_t copy[20];
 for(unsigned i=0;i<20;i++)copy[i]=record[i];
 const char *text=record[0]==0x90?"TripCom":"puter  ";
 for(unsigned i=0;i<7;i++)copy[12+i]=(uint8_t)text[i];
 return enqueue(copy);
}
static inline int n12_info_control_tx(N12KeyControl *keys,const uint8_t *record,int qualified,uint32_t now,N12CanEnqueue enqueue){
 /* PJCAN-derived trial: D4 bit7 changes on accepted INFO press and release.
  * Seed from the current stock record; repeated/rejected enqueues do not toggle.
  * Bit0 of change marks a valid seed; bit7 holds the last accepted state.
  * Other bits, other frames and the original RAM record are preserved. */
 int result;
 if(!keys->gesture.mode)keys->change=0;
 if(qualified && keys->gesture.mode && n12_info_base_low(record,20) && enqueue){
  uint8_t copy[20];
  for(unsigned i=0;i<20;i++)copy[i]=record[i];
  uint8_t change=(keys->change&1u)?(keys->change&0x80u):(copy[15]&0x80u);
  if((keys->pulse||keys->gap)&&!keys->accepted)change^=0x80u;
  copy[15]=(uint8_t)((copy[15]&0x7fu)|change|0x20u|(keys->pulse?0x08u:0u));
  result=enqueue(copy);
  if(result==1)keys->change=(uint8_t)(change|1u);
 }else result=n12_info_tx(record,qualified,keys->pulse,enqueue);
 if(qualified && result==1 && n12_info_base_low(record,20))
  n12_key_control_delivery(keys,now);
 return result;
}
#endif
