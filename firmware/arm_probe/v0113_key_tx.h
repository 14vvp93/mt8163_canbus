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
/* Exact qualified stock text descriptor, shared by ownership and TX. */
static inline int n12_trip_text_record(const uint8_t *record){
 if(!record || (record[0]!=0x90 && record[0]!=0x91) || record[1]!=2 ||
    record[8]!=8 || record[9] || record[10])return 0;
 for(unsigned i=2;i<8;i++)if(record[i])return 0;
 return record[11]==(record[0]==0x90?0xc0:0x87);
}
/* The only qualified 292 group record is the captured stock payload.
 * Never replace or suppress other 292 payloads. */
static inline int n12_lcd_292_record(const uint8_t *record){
 if(!record || record[0]!=0x92 || record[1]!=2 ||
    record[8]!=8 || record[9] || record[10])return 0;
 for(unsigned i=2;i<8;i++)if(record[i])return 0;
 for(unsigned i=11;i<19;i++)if(record[i]!=(i==15?0x20:0))return 0;
 return 1;
}
/* Overlay only the stock text payload, preserving metadata and current base. */
static inline int n12_trip_text_tx(const uint8_t *record,int active,N12CanEnqueue enqueue){
 if(!record || !enqueue)return 0;
 if(!active || !n12_trip_text_record(record))return enqueue(record);
 uint8_t copy[20];
 for(unsigned i=0;i<20;i++)copy[i]=record[i];
 const char *text=active==1 && record[0]==0x90?"Setting":"       ";
 for(unsigned i=0;i<7;i++)copy[12+i]=(uint8_t)text[i];
 if(record[0]==0x91)copy[17]=copy[18]=0;
 return enqueue(copy);
}
#endif
