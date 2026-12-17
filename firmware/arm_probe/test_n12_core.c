#include <assert.h>
#include <stdio.h>
#include "n12_core.h"
#include "n12_protocol.h"
#include "n12_app.h"
#include "bk_integrated.c"
static void observe_bk(void *p,const uint8_t *r,unsigned n,uint32_t tick){bk_observe(p,r,n,tick);}
typedef struct {uint32_t can[146],uart[6],tim[12];unsigned writes;int board,isolate,clock,stuck;uintptr_t ignore,ignore_enable;} Mock;
static uint32_t *reg(Mock*m,uintptr_t a){
 if(a>=N12_CAN_BASE&&a<=N12_CAN_BASE+0x244)return &m->can[(a-N12_CAN_BASE)/4];
 if(a>=N12_UART_BASE&&a<=N12_UART_BASE+0x14)return &m->uart[(a-N12_UART_BASE)/4];
 if(a>=N12_TIM_BASE&&a<=N12_TIM_BASE+0x2c)return &m->tim[(a-N12_TIM_BASE)/4];
 assert(0);return 0;
}
static uint32_t rd(void*p,uintptr_t a){return *reg(p,a);}
static void wr(void*p,uintptr_t a,uint32_t v){
 Mock*m=p;assert(m->board&&m->isolate&&m->clock);m->writes++;if(a==m->ignore||(a==m->ignore_enable&&v))return;*reg(m,a)=v;
 if(a==N12_CAN_BASE&&!m->stuck)m->can[1]=v&3u;
}
static int board(void*p){return ((Mock*)p)->board;}
static int isolate(void*p){return ((Mock*)p)->isolate;}
static int clock_ready(void*p){return ((Mock*)p)->clock;}
typedef struct {unsigned n,events[12];} IrqMock;
static void mask(void*p,unsigned i){IrqMock*m=p;m->events[m->n++]=100+i;}
static void clear(void*p,unsigned i){IrqMock*m=p;m->events[m->n++]=200+i;}
static void priority(void*p,unsigned i,unsigned v){IrqMock*m=p;m->events[m->n++]=300+i*16+v;}
static void unmask(void*p,unsigned i){IrqMock*m=p;m->events[m->n++]=2000+i;}
static unsigned save_irq(void *p){unsigned *v=p,old=*v;*v=0;return old;}
static void restore_irq(void *p,unsigned old){assert(*(unsigned*)p==0);*(unsigned*)p=old;}
int main(void){
 Mock m={0};N12Runtime s;N12CoreOps o={{&m,rd,wr},&m,board,isolate,clock_ready};
 assert(n12_core_prepare(&s,&o,0)==N12_INIT_INVALID);
 assert(n12_core_prepare(&s,&o,4)==N12_INIT_BOARD);
 m.board=1;assert(n12_core_prepare(&s,&o,4)==N12_INIT_ISOLATION);
 m.isolate=1;assert(n12_core_prepare(&s,&o,4)==N12_INIT_CLOCK);
 assert(!m.writes);
 m.clock=1;m.stuck=1;assert(n12_core_prepare(&s,&o,4)==N12_INIT_ENTER);
 assert(m.uart[2]==0&&m.tim[10]==0);
 m.stuck=0;assert(n12_core_prepare(&s,&o,4)==N12_INIT_OK);
 assert(m.can[7]==0x803c0007u&&m.can[135]==1&&m.can[145]==6);
 assert(m.uart[2]==1875&&m.uart[3]==0&&m.tim[10]==359&&m.tim[11]==99&&m.tim[0]==0);
 assert(atomic_load(&s.tick)==0&&atomic_load(&s.can.head)==0);
 n12_core_enable_sources(&o.bus);
 assert(m.can[5]==2&&m.uart[3]==0x202c&&m.tim[3]==1&&m.tim[0]==1);
 assert(n12_core_enqueue_locked(&s,&o.bus,0x55));assert(m.uart[3]==0x20ac);
 m.uart[0]=0x80;n12_core_uart_step(&s,&o.bus);
 assert(m.uart[1]==0x55&&m.uart[3]==0x202c);
 n12_core_disable_sources(&o.bus);
 assert(m.can[5]==0&&m.uart[3]==0&&m.tim[3]==0&&m.tim[0]==0);
 IrqMock q={0};N12IrqOps irq={&q,mask,clear,priority,unmask};
 assert(!n12_core_irq_prepare(0));assert(n12_core_irq_prepare(&irq));
 assert(q.n==9&&q.events[0]==154&&q.events[1]==137&&q.events[2]==130);
 assert(q.events[3]==254&&q.events[4]==1166&&q.events[5]==237&&q.events[6]==895);
 assert(q.events[7]==230&&q.events[8]==784);
 assert(n12_core_irq_enable(&irq)&&q.n==12);
 assert(q.events[9]==2054&&q.events[10]==2037&&q.events[11]==2030);
 q.n=0;m.board=0;
 assert(n12_core_start(&s,&o,&irq,4)==N12_INIT_BOARD&&q.n==0);
 m.board=1;
 /* Simulate writes that silently fail: no source activation or IRQ
  * callbacks are allowed after configuration readback mismatch. */
 const uintptr_t checked[]={N12_CAN_BASE+0x1c,N12_CAN_BASE+0x244,
  N12_UART_BASE+8,N12_TIM_BASE+0x28,N12_TIM_BASE+0x2c};
 for(unsigned i=0;i<sizeof checked/sizeof checked[0];i++){
  *reg(&m,checked[i])=0;m.ignore=checked[i];
  assert(n12_core_start(&s,&o,&irq,4)==N12_INIT_CONFIG&&q.n==0);
  assert(m.uart[3]==0&&m.tim[0]==0&&m.can[5]==0);
 }
 m.ignore=0;
 const uintptr_t enables[]={N12_CAN_BASE+0x14,N12_UART_BASE+0xc,N12_TIM_BASE+0xc,N12_TIM_BASE};
 for(unsigned i=0;i<sizeof enables/sizeof enables[0];i++){
  q.n=0;m.ignore_enable=enables[i];
  assert(n12_core_start(&s,&o,&irq,4)==N12_INIT_ACTIVATE);
  assert(q.n==9&&m.can[5]==0&&m.uart[3]==0&&m.tim[3]==0&&m.tim[0]==0);
 }
 q.n=0;m.ignore_enable=0;
 assert(n12_core_start(&s,&o,&irq,4)==N12_INIT_OK&&q.n==12);
 assert(m.can[5]==2&&m.uart[3]==0x202c&&m.tim[0]==1);
 q.n=0;n12_core_stop(&o.bus,&irq);
 assert(q.n==6&&q.events[0]==154&&q.events[3]==254);
 assert(m.can[5]==0&&m.uart[3]==0&&m.tim[0]==0);
 BkState bk;bk_reset(&bk);
 N12Sample sample={0};sample.bytes[0]=1;sample.bytes[1]=2;sample.bytes[10]=8;
 sample.bytes[15]=0x13;sample.bytes[16]=0x88;sample.tick=123;
 assert(N12CanQueue_push(&s.can,sample));
 assert(n12_core_drain(&s,&bk,observe_bk,0)==0);
 assert(n12_core_drain(&s,&bk,observe_bk,1)==1);
 BkFields fields;compact_decode(&bk.raw,&fields);
 assert(fields.speed_centi_kmh==5000&&bk_fresh(&bk.age,0,124,1));
 assert(!bk_fresh(&bk.age,0,125,1));
 assert(n12_core_drain(&s,&bk,observe_bk,1)==0);
 static const unsigned ids[]={0x201,0x420,0x265,0x433,0x285,0x400,0x460,0x2a0,0x295};
 static const unsigned dlcs[]={8,8,2,8,3,8,8,4,7};
 bk_reset(&bk);
 for(unsigned i=0;i<9;i++){
  N12Sample v={0};v.bytes[0]=(uint8_t)ids[i];v.bytes[1]=(uint8_t)(ids[i]>>8);
  v.bytes[10]=(uint8_t)dlcs[i];v.tick=200+i;
  assert(N12CanQueue_push(&s.can,v));
 }
 assert(n12_core_drain(&s,&bk,observe_bk,4)==4);
 assert(bk.raw.valid==15&&bk.age.seen==15);
 assert(n12_core_drain(&s,&bk,observe_bk,9)==5);
 assert(bk.raw.valid==511&&bk.age.seen==511);
 for(unsigned i=0;i<9;i++)assert(bk.age.last[i]==200+i);
 for(unsigned i=0;i<9;i++){
  N12Sample v={0};v.bytes[0]=(uint8_t)ids[i];v.bytes[1]=(uint8_t)(ids[i]>>8);
  v.bytes[10]=(uint8_t)(dlcs[i]-1);v.tick=999;
  assert(N12CanQueue_push(&s.can,v));
 }
 assert(n12_core_drain(&s,&bk,observe_bk,9)==9);
 for(unsigned i=0;i<9;i++)assert(bk.age.last[i]==200+i);
 assert(n12_crc((const uint8_t *)"123456789",9)==0x29b1);
 N12Parser parser={0};N12Frame frame={0},decoded={0};uint8_t wire[N12_WIRE_MAX];
 for(unsigned len=0;len<=48;len++)for(unsigned pattern=0;pattern<256;pattern++){
  frame.len=(uint8_t)len;frame.type=(uint8_t)pattern;frame.seq=(uint16_t)(pattern*257u);
  for(unsigned j=0;j<len;j++)frame.data[j]=(uint8_t)(pattern+j);
  unsigned n=n12_encode(&frame,wire);
  assert(n==len+9&&wire[n-1]==0);
  for(unsigned j=0;j<n;j++)assert(n12_parse(&parser,wire[j],&decoded)==(j+1==n));
  assert(decoded.len==len&&decoded.type==frame.type&&decoded.seq==frame.seq);
  for(unsigned j=0;j<len;j++)assert(decoded.data[j]==frame.data[j]);
 }
 frame.len=49;assert(!n12_encode(&frame,wire));
 for(unsigned j=0;j<100;j++)assert(!n12_parse(&parser,1,&decoded));
 assert(n12_parse(&parser,0,&decoded)==-1);
 frame.len=1;frame.data[0]=42;unsigned n=n12_encode(&frame,wire);
 for(unsigned j=0;j<n;j++)assert(n12_parse(&parser,wire[j],&decoded)==(j+1==n));
 wire[n-2]^=1;if(!wire[n-2])wire[n-2]=2;
 for(unsigned j=0;j<n-1;j++)assert(!n12_parse(&parser,wire[j],&decoded));
 assert(n12_parse(&parser,0,&decoded)==-1);
 N12ByteQueue_init(&s.tx);
 n12_core_enable_sources(&o.bus);
 for(unsigned i=0;i<120;i++)assert(N12ByteQueue_push(&s.tx,(uint8_t)i));
 uint8_t byte;
 for(unsigned i=0;i<110;i++)assert(N12ByteQueue_pop(&s.tx,&byte)&&byte==i);
 uint8_t packet[57];for(unsigned i=0;i<57;i++)packet[i]=(uint8_t)(200+i);
 assert(n12_core_enqueue_frame_locked(&s,&o.bus,packet,57));
 assert(atomic_load(&s.tx.head)==49);
 unsigned writes=m.writes;
 assert(!n12_core_enqueue_frame_locked(&s,&o.bus,packet,127));
 assert(!n12_core_enqueue_frame_locked(&s,&o.bus,packet,0));
 assert(!n12_core_enqueue_frame_locked(&s,&o.bus,0,1));
 assert(atomic_load(&s.tx.head)==49&&m.writes==writes);
 for(unsigned i=110;i<120;i++)assert(N12ByteQueue_pop(&s.tx,&byte)&&byte==i);
 for(unsigned i=0;i<57;i++)assert(N12ByteQueue_pop(&s.tx,&byte)&&byte==packet[i]);
 assert(!N12ByteQueue_pop(&s.tx,&byte));
 assert(n12_core_enqueue_frame_locked(&s,&o.bus,packet,57));
 m.uart[0]=0x80;
 for(unsigned i=0;i<57;i++){n12_core_uart_isr(&s,&o.bus);assert(m.uart[1]==packet[i]);}
 assert(!(m.uart[3]&0x80));
 N12Session session={0};N12Frame request={.type=N12_HELLO},reply={0};
 assert(!session.ready);
 request.len=1;assert(!n12_hello_prepare(&session,&request,0,&reply));
 request.len=0;request.type=99;assert(!n12_hello_prepare(&session,&request,0,&reply));
 request.type=N12_HELLO;
 assert(n12_hello_prepare(&session,&request,0x12345678,&reply));
 assert(!session.ready&&reply.type==N12_HELLO_REPLY&&reply.len==8&&reply.seq==0);
 assert(reply.data[0]==3&&reply.data[1]==0&&reply.data[2]==0&&reply.data[3]==0);
 assert(reply.data[4]==0x78&&reply.data[5]==0x56&&reply.data[6]==0x34&&reply.data[7]==0x12);
 unsigned reply_n=n12_encode(&reply,wire);
 assert(n12_core_enqueue_frame_locked(&s,&o.bus,wire,reply_n));
 n12_hello_commit(&session);assert(session.ready&&session.next_seq==1);
 assert(n12_hello_prepare(&session,&request,1,&reply)&&!session.ready&&reply.seq==1);
 session.next_seq=65535;assert(n12_hello_prepare(&session,&request,2,&reply)&&reply.seq==65535);
 n12_hello_commit(&session);assert(session.ready&&session.next_seq==0);
 N12Link link={0};
 N12ByteQueue_init(&s.rx);N12ByteQueue_init(&s.tx);
 request=(N12Frame){.type=N12_HELLO};
 unsigned hello_n=n12_encode(&request,wire);
 for(unsigned i=0;i<hello_n;i++){
  m.uart[0]=0x20;m.uart[1]=wire[i];n12_core_uart_isr(&s,&o.bus);
 }
 assert(n12_link_rx(&link,&s,2)==2&&!link.pending);
 assert(n12_link_rx(&link,&s,128)==hello_n-2&&link.pending&&!link.session.ready);
 for(unsigned i=0;i<127;i++)assert(N12ByteQueue_push(&s.tx,0x55));
 assert(!n12_link_reply_locked(&link,&s,&o.bus)&&link.pending&&!link.session.ready);
 assert(!n12_link_rx(&link,&s,128));
 for(unsigned i=0;i<127;i++)assert(N12ByteQueue_pop(&s.tx,&byte)&&byte==0x55);
 assert(n12_link_reply_locked(&link,&s,&o.bus)&&!link.pending&&link.session.ready);
 parser=(N12Parser){0};unsigned received=0;
 while(N12ByteQueue_pop(&s.tx,&byte)){
  int result=n12_parse(&parser,byte,&decoded);assert(result>=0);received+=(unsigned)result;
 }
 assert(received==1&&decoded.type==N12_HELLO_REPLY&&decoded.len==8&&decoded.seq==0);
 assert(!n12_link_reply_locked(&link,&s,&o.bus));
 N12Telemetry telemetry={0};
 N12ByteQueue_init(&s.tx);
 for(unsigned i=0;i<N12_TELEMETRY_SLOTS;i++){
  N12Sample v={0};v.bytes[0]=(uint8_t)n12_ids[i];v.bytes[1]=(uint8_t)(n12_ids[i]>>8);
  v.bytes[10]=(uint8_t)n12_dlcs[i];v.tick=100;
  assert(N12CanQueue_push(&s.can,v));
 }
 assert(n12_core_drain(&s,&telemetry,n12_telemetry_observe,N12_TELEMETRY_SLOTS)==N12_TELEMETRY_SLOTS);
 link.session.ready=0;
 assert(!n12_telemetry_send_locked(&telemetry,&link,&s,&o.bus,100));
 link.session.ready=1;
 for(unsigned i=0;i<N12_TELEMETRY_SLOTS;i++){
  unsigned now=100+i*20;
  assert(n12_telemetry_send_locked(&telemetry,&link,&s,&o.bus,now));
  assert(!n12_telemetry_send_locked(&telemetry,&link,&s,&o.bus,now));
  parser=(N12Parser){0};received=0;
  while(N12ByteQueue_pop(&s.tx,&byte)){
   int result=n12_parse(&parser,byte,&decoded);assert(result>=0);received+=(unsigned)result;
  }
  assert(received==1&&decoded.type==N12_TELEMETRY&&decoded.len==7+n12_dlcs[i]);
  assert((unsigned)(decoded.data[4]|(decoded.data[5]<<8))==n12_ids[i]);
  assert(decoded.data[0]==100&&decoded.data[6]==n12_dlcs[i]);
 }
 assert(!n12_telemetry_send_locked(&telemetry,&link,&s,&o.bus,300));
 assert(n12_telemetry_send_locked(&telemetry,&link,&s,&o.bus,600));
 N12ByteQueue_init(&s.tx);
 n12_telemetry_resync(&telemetry);
 for(unsigned i=0;i<127;i++)assert(N12ByteQueue_push(&s.tx,0));
 uint16_t seq=link.session.next_seq;
 assert(!n12_telemetry_send_locked(&telemetry,&link,&s,&o.bus,620));
 assert(link.session.next_seq==seq);
 N12ByteQueue_init(&s.tx);
 assert(n12_telemetry_send_locked(&telemetry,&link,&s,&o.bus,620));
 assert(!n12_telemetry_send_locked(&telemetry,&link,&s,&o.bus,2101));
 /* Unnegotiated or blocked native output still expires old samples.
  * A later full timer wrap cannot publish them again. */
 N12Telemetry expired={0};N12Sample stale={0};stale.bytes[0]=1;stale.bytes[1]=2;stale.bytes[10]=8;
 n12_telemetry_observe(&expired,stale.bytes,20,100);
 stale.bytes[11]=99;n12_telemetry_observe(&expired,stale.bytes,20,99);
 assert(expired.slot[0].data[0]==0&&expired.slot[0].tick==100);
 link.session.ready=0;
 assert(!n12_telemetry_send_locked(&expired,&link,&s,&o.bus,2101)&&!expired.slot[0].seen);
 assert(!n12_telemetry_send_locked(&expired,&link,&s,&o.bus,100+UINT32_MAX/2u));
 assert(!n12_telemetry_send_locked(&expired,&link,&s,&o.bus,99));
 link.session.ready=1;N12ByteQueue_init(&s.tx);
 assert(!n12_telemetry_send_locked(&expired,&link,&s,&o.bus,100));
 n12_telemetry_observe(&expired,stale.bytes,20,100);
 assert(n12_telemetry_send_locked(&expired,&link,&s,&o.bus,100));
 N12Diagnostics diag={0};
 N12ByteQueue_init(&s.tx);
 atomic_store(&s.can_dropped,0x12345678u);
 atomic_store(&s.uart_dropped,0xabcdef01u);
 telemetry.coalesced=7;
 link.session.ready=0;
 assert(!n12_diagnostics_send_locked(&diag,&telemetry,&link,&s,&o.bus,3000));
 link.session.ready=1;
 for(unsigned i=0;i<127;i++)assert(N12ByteQueue_push(&s.tx,0));
 seq=link.session.next_seq;
 assert(!n12_diagnostics_send_locked(&diag,&telemetry,&link,&s,&o.bus,3000));
 assert(!diag.sent&&link.session.next_seq==seq);
 N12ByteQueue_init(&s.tx);
 assert(n12_diagnostics_send_locked(&diag,&telemetry,&link,&s,&o.bus,3000));
 parser=(N12Parser){0};received=0;
 while(N12ByteQueue_pop(&s.tx,&byte)){
  int result=n12_parse(&parser,byte,&decoded);assert(result>=0);received+=(unsigned)result;
 }
 assert(received==1&&decoded.type==N12_DIAGNOSTICS&&decoded.len==16&&decoded.seq==seq);
 const uint8_t expected_diag[]={0xb8,0x0b,0,0,0x78,0x56,0x34,0x12,1,0xef,0xcd,0xab,7,0,0,0};
 for(unsigned i=0;i<16;i++)assert(decoded.data[i]==expected_diag[i]);
 assert(!n12_diagnostics_send_locked(&diag,&telemetry,&link,&s,&o.bus,3999));
 assert(n12_diagnostics_send_locked(&diag,&telemetry,&link,&s,&o.bus,4000));
 N12App app;n12_app_init(&app);n12_runtime_init(&s);
 unsigned irq_state=1;N12Critical critical={&irq_state,save_irq,restore_irq};
 atomic_store(&s.tick,100);
 sample.tick=100;assert(N12CanQueue_push(&s.can,sample));
 assert(n12_app_step(&app,&s,&o.bus,&critical)==1&&irq_state==1);
 assert(!N12ByteQueue_pop(&s.tx,&byte));
 request=(N12Frame){.type=N12_HELLO};
 hello_n=n12_encode(&request,wire);
 for(unsigned i=0;i<hello_n;i++)assert(N12ByteQueue_push(&s.rx,wire[i]));
 for(unsigned i=0;i<127;i++)assert(N12ByteQueue_push(&s.tx,0));
 assert(n12_app_step(&app,&s,&o.bus,&critical)==hello_n);
 assert(app.link.pending&&!app.link.session.ready);
 N12ByteQueue_init(&s.tx);irq_state=0;
 assert(n12_app_step(&app,&s,&o.bus,&critical)==3&&irq_state==0);
 parser=(N12Parser){0};received=0;
 const unsigned types[]={N12_HELLO_REPLY,N12_TELEMETRY,N12_DIAGNOSTICS};
 while(N12ByteQueue_pop(&s.tx,&byte)){
  int result=n12_parse(&parser,byte,&decoded);assert(result>=0);
  if(result){assert(received<3&&decoded.type==types[received]&&decoded.seq==received);received++;}
 }
 assert(received==3);
 atomic_store(&s.tick,120);
 for(unsigned i=0;i<hello_n;i++)assert(N12ByteQueue_push(&s.rx,wire[i]));
 assert(n12_app_step(&app,&s,&o.bus,&critical)==hello_n+3);
 assert(app.link.session.next_seq==6&&irq_state==0);
 puts("N12 core integration tests passed");
}
