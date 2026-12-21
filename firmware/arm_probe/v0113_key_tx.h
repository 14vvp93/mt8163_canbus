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
 if(!record || !enqueue)return 0;
 if(!qualified || !keys->gesture.mode || !n12_info_record(record,20))return enqueue(record);
 uint8_t copy[20];
 for(unsigned i=0;i<11;i++)copy[i]=record[i];
 for(unsigned i=11;i<20;i++)copy[i]=0;
 copy[11]=0x80;
 copy[15]=keys->pulse?0xa8:((keys->gap||keys->change)?0xa0:0x20);
 int result=enqueue(copy);
 if(result==1){
  if(keys->pulse||keys->gap)keys->change=1;
  n12_key_control_delivery(keys,now);
 }
 return result;
}
#endif
