#include "n12_recovery.h"
#include <assert.h>
#include <stdio.h>
typedef struct {uint32_t ctrl;unsigned writes;} Mock;
static uint32_t rd(void *p,uintptr_t a){assert(a==N12_UART_BASE+0xc);return ((Mock*)p)->ctrl;}
static void wr(void *p,uintptr_t a,uint32_t v){assert(a==N12_UART_BASE+0xc);Mock *m=p;m->ctrl=v;m->writes++;}
static void can(N12Runtime *r,unsigned id,unsigned n,unsigned key,uint32_t tick){
 N12Sample v={0};v.bytes[0]=(uint8_t)id;v.bytes[1]=(uint8_t)(id>>8);v.bytes[10]=(uint8_t)n;v.bytes[17]=(uint8_t)key;v.tick=tick;
 assert(N12CanQueue_push(&r->can,v));
}
static void fill(N12Runtime *r){for(unsigned i=0;i<127;i++)assert(N12ByteQueue_push(&r->tx,0x55));}
static void drain(N12Runtime *r,unsigned n){uint8_t c;for(unsigned i=0;i<n;i++)assert(N12ByteQueue_pop(&r->tx,&c)&&c==0x55);}
static void key(N12Runtime *r,unsigned raw){
 uint8_t wire[5],c;for(unsigned i=0;i<5;i++)assert(N12ByteQueue_pop(&r->tx,&wire[i]));
 assert(n12_stock_uart_validate(2,0,0x12,wire,5)&&wire[3]==raw);
 assert(!N12ByteQueue_pop(&r->tx,&c));
}
int main(void){
 N12Runtime r;N12Recovery s;Mock m={0};N12Bus bus={&m,rd,wr};
 N12LcdFrames base={0};N12LcdOutput out;
 n12_runtime_init(&r);n12_rec_init_locked(&s,&r,7,20);
 assert(s.fault==N12_REC_START&&!s.model.core.qualified);
 assert(!n12_rec_rearm_locked(&s,&r,&bus,0,0));
 assert(n12_rec_rearm_locked(&s,&r,&bus,1,0));key(&r,0);
 assert(n12_lcd_text(&s.model.core.display.lcd,(const uint8_t*)"MAZDA",5));
 fill(&r);can(&r,0x470,8,4,100);
 assert(n12_rec_can_locked(&s,&r,&bus,100)&&s.pending.count==1&&s.model.keys.active==0x31);
 unsigned writes=m.writes;
 can(&r,0x470,8,0,101);
 assert(!n12_rec_can_locked(&s,&r,&bus,101)&&s.pending.count==1&&m.writes==writes);
 assert(!n12_rec_adc_locked(&s,&r,&bus,4,2176,101));
 assert(!n12_rec_event_locked(&s,&r,&bus,&base,0,101,1,0,7,&out));
 drain(&r,127);
 assert(n12_rec_service_locked(&s,&r,&bus,102)==N12_REC_READY&&!s.pending.count);key(&r,0x31);
 assert(n12_rec_can_locked(&s,&r,&bus,102));key(&r,0);
 /* Timeout wins over newly available TX capacity. */
 fill(&r);can(&r,0x470,8,4,110);
 assert(n12_rec_can_locked(&s,&r,&bus,110)&&s.pending.count);
 drain(&r,127);
 assert(n12_rec_service_locked(&s,&r,&bus,130)==N12_REC_BLOCKED);
 assert(s.fault==N12_REC_TX&&!s.pending.count&&!s.model.keys.active&&!s.model.core.qualified);
 assert(s.model.core.display.lcd.enabled);
 assert(n12_rec_rearm_locked(&s,&r,&bus,1,0));key(&r,0);
 /* Queue overflow invalidates pending and all receive history. */
 fill(&r);can(&r,0x470,8,4,140);
 assert(n12_rec_can_locked(&s,&r,&bus,140)&&s.pending.count);
 for(unsigned i=0;i<15;i++)can(&r,0x401,4,0,141);
 N12Sample v={0};assert(!N12CanQueue_push(&r.can,v));atomic_fetch_add(&r.can_dropped,1);
 assert(n12_rec_service_locked(&s,&r,&bus,142)==N12_REC_BLOCKED);
 assert(s.fault==N12_REC_CAN&&!s.pending.count&&!s.model.core.qualified&&!N12CanQueue_pop(&r.can,&v));
 assert(!n12_rec_rearm_locked(&s,&r,&bus,1,0)); /* published bytes retained */
 drain(&r,127);
 assert(n12_rec_rearm_locked(&s,&r,&bus,1,0));key(&r,0);
 /* RX-only discontinuity does not erase CAN acquisition qualification. */
 N12StockRequest request;
 assert(N12ByteQueue_push(&r.rx,0xfd));
 assert(n12_rec_rx_locked(&s,&r,1,&request)==N12_RX_MORE);
 atomic_fetch_add(&r.uart_errors,1);
 assert(n12_rec_rx_locked(&s,&r,8,&request)==N12_RX_GAP);
 assert(!s.fault&&s.model.core.qualified);
 n12_rec_fault_locked(&s,&r,N12_REC_LINK);
 assert(s.fault==N12_REC_LINK&&!s.model.core.qualified);
 assert(n12_rec_rearm_locked(&s,&r,&bus,1,0));key(&r,0);
 /* Timestamp wrap is allowed, reordered or stale record is a fault. */
 can(&r,0x401,4,0,UINT32_MAX);
 assert(n12_rec_can_locked(&s,&r,&bus,0)&&!s.fault);
 can(&r,0x401,4,0,0);assert(n12_rec_can_locked(&s,&r,&bus,0)&&!s.fault);
 can(&r,0x401,4,0,UINT32_MAX);
 assert(n12_rec_can_locked(&s,&r,&bus,1)&&s.fault==N12_REC_CAN);
 assert(n12_rec_rearm_locked(&s,&r,&bus,1,0));key(&r,0);
 can(&r,0x401,4,0,1);
 assert(n12_rec_can_locked(&s,&r,&bus,3000)&&s.fault==N12_REC_CAN);
 assert(n12_rec_rearm_locked(&s,&r,&bus,1,0));key(&r,0);
 assert(!n12_rec_event_locked(&s,&r,&bus,0,0,3001,1,0,7,&out)&&s.fault==N12_REC_CAN);
 /* Borrowed invalid record triggers a full flush, not a second consume. */
 assert(n12_rec_rearm_locked(&s,&r,&bus,1,0));key(&r,0);
 can(&r,0x401,9,0,3002);can(&r,0x401,4,0,3002);
 assert(n12_rec_can_locked(&s,&r,&bus,3002)&&s.fault==N12_REC_CAN);
 assert(!n12_can_peek(&r.can));
 /* Full seven-message event fits retained storage; retry must not
  * regenerate the model or overwrite any payload on a blocked call. */
 assert(n12_rec_rearm_locked(&s,&r,&bus,1,0));key(&r,0);
 N12StockService *st=&s.model.core.stock;
 st->gate2=1;st->refresh_count=5;st->state.uart31[0]=1;
 st->state.uart40[0]=2;st->state.fields[0]=3;st->record29[0]=4;
 fill(&r);
 assert(!n12_rec_event_locked(&s,&r,&bus,&base,0,3003,1,0,7,&out));
 assert(s.pending.count==7&&s.pending_since==3003);
 N12StockBatch retained=s.pending;
 assert(!n12_rec_adc_locked(&s,&r,&bus,4,2176,3004));
 assert(!n12_rec_event_locked(&s,&r,&bus,&base,0,3004,1,1,7,&out));
 assert(s.pending.count==7&&s.pending_since==3003);
 for(unsigned i=0;i<7;i++){
  assert(s.pending.messages[i].type==retained.messages[i].type);
  assert(s.pending.messages[i].length==retained.messages[i].length);
  for(unsigned j=0;j<retained.messages[i].length;j++)
   assert(s.pending.messages[i].data[j]==retained.messages[i].data[j]);
 }
 drain(&r,127);
 assert(n12_rec_service_locked(&s,&r,&bus,3005)==N12_REC_READY&&!s.pending.count);
 for(unsigned i=0;i<7;i++){
  uint8_t expected[14],byte;
  N12StockMessage *msg=&retained.messages[i];
  unsigned n=n12_stock_uart_encode(2,0,msg->type,msg->data,msg->length,expected,sizeof expected);
  assert(n);
  for(unsigned j=0;j<n;j++)assert(N12ByteQueue_pop(&r.tx,&byte)&&byte==expected[j]);
 }
 uint8_t byte;assert(!N12ByteQueue_pop(&r.tx,&byte));
 /* Passive vehicle state shares the recovery qualification boundary. */
 BkFields motion;BkAmbient ambient;BkClimate climate;
 assert(!bk_read_motion(&s.vehicle,3005,100,&motion));
 N12Sample m201={0};m201.bytes[0]=1;m201.bytes[1]=2;m201.bytes[10]=8;
 m201.bytes[11]=5;m201.bytes[12]=0x92;m201.bytes[15]=0x13;m201.bytes[16]=0x88;
 m201.tick=3006;
 assert(N12CanQueue_push(&r.can,m201));
 unsigned before=m.writes;
 assert(n12_rec_can_locked(&s,&r,&bus,3010));
 assert(bk_read_motion(&s.vehicle,3010,4,&motion)&&motion.rpm_raw==1426&&motion.speed_centi_kmh==5000);
 assert(!bk_read_motion(&s.vehicle,3011,4,&motion));
 assert(m.writes==before&&!N12ByteQueue_pop(&r.tx,&byte));
 can(&r,0x433,8,240,3010);assert(n12_rec_can_locked(&s,&r,&bus,3010));
 assert(bk_read_ambient(&s.vehicle,3010,0,&ambient)&&ambient.candidate_c==0);
 can(&r,0x2a0,4,0,3010);assert(n12_rec_can_locked(&s,&r,&bus,3010));
 assert(bk_read_climate(&s.vehicle,3010,0,&climate));
 atomic_fetch_add(&r.can_dropped,1);
 assert(n12_rec_service_locked(&s,&r,&bus,3011)==N12_REC_BLOCKED);
 assert(!bk_read_motion(&s.vehicle,3011,100,&motion));
 assert(!bk_read_ambient(&s.vehicle,3011,100,&ambient));
 assert(!bk_read_climate(&s.vehicle,3011,100,&climate));
 puts("Recovery: backpressure, timeout, overflow, RX gap, timestamp wrap, rearm passed");
}
