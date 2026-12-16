#include "n12_recovery.h"
#include "n12_trip_page.h"
#include "bk_raw_signals.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "n12_test_trace.h"
typedef struct {uint32_t ctrl;} Mock;
static uint32_t rd(void *p,uintptr_t a){assert(a==N12_UART_BASE+0xc);return ((Mock*)p)->ctrl;}
static void wr(void *p,uintptr_t a,uint32_t v){assert(a==N12_UART_BASE+0xc);((Mock*)p)->ctrl=v;}
static unsigned compare(N12Runtime *r,const N12StockBatch *b){
 unsigned total=0;uint8_t c;
 trace_byte(b->count);
 for(unsigned j=0;j<b->count;j++){
  const N12StockMessage *m=&b->messages[j];uint8_t wire[14];
  unsigned n=n12_stock_uart_encode(2,0,m->type,m->data,m->length,wire,sizeof wire);
  assert(n);trace_byte(n);
  for(unsigned k=0;k<n;k++){assert(N12ByteQueue_pop(&r->tx,&c)&&c==wire[k]);trace_byte(c);total++;}
 }
 assert(!N12ByteQueue_pop(&r->tx,&c));return total;
}
int main(int argc,char **argv){
 trace_open(argc,argv);
 N12Runtime r;N12Recovery s;N12QualifiedKeys reference;Mock m={0};N12Bus bus={&m,rd,wr};
 N12StockBatch expected={0};N12LcdFrames base={0};N12LcdOutput a={0},b={0};
 const uint8_t aux[]={12,6,2};
 unsigned session,id,dlc,previous=0,count=0,sessions=0,total=0,motion=0,trip=0,ambient=0;
 unsigned minrpm=65535,maxrpm=0,observed=0,ignored=0,short401=0;
 N12TripPage page={0};
 unsigned fuel_steps[256]={0},fuel_wrap=0;uint8_t prev_fuel=0,have_fuel=0;
 unsigned source_counts[9]={0},can_count=0,spi_count=0;
 const uint16_t ids[]={0x201,0x420,0x265,0x433,0x285,0x400,0x460,0x2a0,0x295};
 const uint32_t limits[9]={0};
 while(scanf("%u%x%u",&session,&id,&dlc)==3){
  assert(session&&id<=0x7ff&&dlc<=8);
  if(session!=previous){
   n12_runtime_init(&r);n12_rec_init_locked(&s,&r,0,20);
   assert(n12_rec_rearm_locked(&s,&r,&bus,1,0));
   n12_qkeys_init(&reference,0);n12_qkeys_qualify(&reference,0);
   previous=session;sessions++;n12_page_clear(&page);have_fuel=0;
   BkSnapshot empty;assert(bk_snapshot(&s.vehicle,count,limits,&empty)&&!empty.fresh);
  }
  N12Sample v={0};v.tick=count++;v.bytes[0]=(uint8_t)id;v.bytes[1]=(uint8_t)(id>>8);v.bytes[10]=(uint8_t)dlc;
  for(unsigned k=0;k<dlc;k++){unsigned x;assert(scanf("%x",&x)==1&&x<=255);v.bytes[11+k]=(uint8_t)x;}
  n12_qkeys_rx(&reference,(uint16_t)id,v.bytes+11,dlc,v.tick,v.tick,&expected);
  assert(N12CanQueue_push(&r.can,v)&&n12_rec_can_locked(&s,&r,&bus,v.tick)&&!s.fault);
  total+=compare(&r,&expected);
  assert(!n12_page_reset_candidate(&page,v.tick,100,1));
  BkSnapshot snap;assert(bk_snapshot(&s.vehicle,v.tick,limits,&snap));
  unsigned fresh=0;
  for(unsigned k=0;k<9;k++)if(id==ids[k]){fresh=1u<<k;source_counts[k]++;observed++;}
  if(!fresh)ignored++;
  assert(snap.fresh==fresh&&snap.fields.valid==fresh);
  BkRawSignals raw;assert(bk_raw_signals(&s.vehicle,v.tick,limits,&raw)&&raw.fresh==fresh);
  if(id==0x201)assert(raw.engine_word2>=15124&&raw.engine_word2<=19804);
  if(id==0x433)assert(raw.body_b2==8&&raw.door_mask==(v.bytes[11]&240u));
  if(id==0x420){
   assert(raw.distance_candidate_byte==0x9e);
   if(have_fuel){fuel_steps[bk_fuel_delta(prev_fuel,raw.fuel_counter)]++;if(raw.fuel_counter<prev_fuel)fuel_wrap++;}
   prev_fuel=raw.fuel_counter;have_fuel=1;
  }
  if(id==0x401){assert(dlc==1&&s.model.core.stock.state.seen401&&!(s.model.core.stock.state.status_ed&64u));short401++;}
  assert(s.model.keys.gate==(s.model.core.stock.state.seen401&&!s.model.core.stock.state.seen433));
  if(id==0x420)assert(snap.fields.coolant_candidate_c>=96&&snap.fields.coolant_candidate_c<=101&&snap.fields.fuel_counter==v.bytes[13]);
  if(id==0x265)assert(snap.fields.left==!!(v.bytes[11]&32u)&&!snap.fields.right);
  if(id==0x433)assert(snap.door_raw==(v.bytes[11]&240u)&&!(snap.door_raw&0x70u));
  if(id==0x460)assert(!memcmp(snap.restraint_raw,v.bytes+11,8));
  assert(!snap.climate.setpoint_valid);
  unsigned mask=n12_qkeys_event(&reference,&base,aux,v.tick,1,1,7,&expected,&a);
  unsigned actual=n12_rec_event_locked(&s,&r,&bus,&base,aux,v.tick,1,1,7,&b);
  assert(mask==actual);trace_lcd(actual,&b);
  if(mask&1){can_count++;assert(a.can_id==b.can_id&&!memcmp(a.can_data,b.can_data,8));}
  if(mask&2){spi_count++;assert(a.spi.length==b.spi.length&&!memcmp(a.spi.wire,b.spi.wire,a.spi.length));}
  total+=compare(&r,&expected);
  if(id==0x201){BkFields f;assert(bk_read_motion(&s.vehicle,v.tick,0,&f)&&!f.speed_centi_kmh);
   if(f.rpm_raw<minrpm)minrpm=f.rpm_raw;
   if(f.rpm_raw>maxrpm)maxrpm=f.rpm_raw;
   motion++;}
  if(id==0x400){BkTrip t;assert(bk_read_trip(&s.vehicle,v.tick,0,&t)&&t.speed==34&&t.available==2&&t.average==121);trip++;}
  if(id==0x433){BkAmbient a1;assert(bk_read_ambient(&s.vehicle,v.tick,0,&a1)&&a1.candidate_c==0);ambient++;}
 }
 assert(feof(stdin)&&count==14292&&sessions==7&&motion==1086&&trip==1085&&ambient==1084);
 assert(minrpm==636&&maxrpm==1946);
 const unsigned expected_counts[]={1086,1086,2186,1084,1087,1085,1087,0,0};
 for(unsigned k=0;k<9;k++)assert(source_counts[k]==expected_counts[k]);
 assert(observed==8701&&ignored==5591&&short401==3535);
 assert(total==29088);
 assert(fuel_steps[0]==920&&fuel_steps[1]==158&&fuel_steps[2]==1&&fuel_wrap==1);
 for(unsigned j=3;j<256;j++)assert(!fuel_steps[j]);
 printf("Coverage: %u observed, %u outside BK observer, %u short 401, %u CAN and %u SPI candidates\n",observed,ignored,short401,can_count,spi_count);
 printf("Public MS replay: %u frames, %u sessions, %u matching UART bytes, RPM raw %u..%u\n",count,sessions,total,minrpm,maxrpm);
 trace_close();
}
