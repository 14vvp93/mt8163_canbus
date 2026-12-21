/* Exercise the real compiled RX, foreground, callback and CAN TX boundaries
 * with stock RAM / function substitutions. Neither profile touches hardware. */
#include <assert.h>
#include <string.h>
#define N12_TARGET_TEST
#include "v0113_session.c"
#include "v0113_key_target.c"
#include "v0113_uart_trial.c"
static uint8_t mode=2,alt,cf=1,marker;
static uint8_t record[20]={0x8f,2,0,0,0,0,0,0,8,0,0,0x80};
static uint8_t text1[20]={0x90,2,0,0,0,0,0,0,8,0,0,0xc0,'A'};
static uint8_t text2[20]={0x91,2,0,0,0,0,0,0,8,0,0,0x87,'B'};
static uint8_t other[20]={0x92,2,0,0,0,0,0,0,8,0,0,0};
static N12V0113TxView queue={0x20001008u,0,0,256};
static unsigned installed,uart_count,media_count,can_count,stock_count,diag_count;
static uint8_t last_diag[BK_WIRE_SIZE];
static int diag_ok=1;
static uint8_t stock_raw,stock_marker;
static uint8_t media_log[4],can_byte,sent[20];
static int can_ok=1;
void *n12_target_test_ram(uintptr_t address){
 switch(address){
 case 0x20000504u:return &mode;
 case 0x200003b6u:return &alt;
 case 0x200003cfu:return &cf;
 case 0x200003d2u:return &marker;
 case 0x20000cfcu:return &queue;
 case 0x200004a0u:return record;
 case 0x200004b4u:return text1;
 case 0x200004c8u:return text2;
 default:assert(0);return 0;
 }
}
int n12_key_hook_target(uint32_t hook,int enable){
 assert(hook && installed!=(unsigned)enable);installed=enable;return 1;
}
void n12_target_test_stock(uint8_t raw,uint8_t key_marker){stock_count++;stock_raw=raw;stock_marker=key_marker;}
int n12_target_test_send(uint8_t cmd,const uint8_t *p,unsigned n){
 assert(cmd==0x12 && n==1 && media_count<sizeof media_log);
 media_log[media_count++]=*p;return 1;
}
int n12_target_test_can(const uint8_t *p){can_count++;can_byte=p[15];memcpy(sent,p,20);return can_ok;}
int n12_v0113_stock_enqueue(volatile N12V0113TxView *u,const uint8_t *p,unsigned n){
 assert(u==&queue && n==BK_WIRE_SIZE && p[0]==0xfc && p[1]==16 && p[2]==0xb1);
 assert(p[3]=='B' && p[4]=='K' && p[5]==1);
 uint8_t sum=0;for(unsigned i=1;i<16;i++)sum+=p[i];assert(p[16]==sum);
 if((p[6]&127)>=9){
  assert(p[6]>=0x89 && p[6]<=0x8e && !p[7]);
  if(!diag_ok)return 0;
  memcpy(last_diag,p,n);diag_count++;return 1;
 }
 uart_count++;return 1;
}
static void frame401(void){
 uint8_t r[20]={1,4};r[10]=1;n12_v0113_observe_record(r);
}
static void advance(uint32_t ticks){n12_v0113_ticks+=ticks;}
static void key(uint8_t raw,uint32_t duration){
 callback(raw,1);advance(duration);callback(raw,0);
}
int main(void){
 uint8_t start[]={7,0xb0,'B','K',1,1};
 frame401();
 if(!N12_FUNCTIONAL_TRIAL){
  assert(!n12_trial_rx(start,6));n12_trial_session_service();
  assert(!session_active && !installed && !uart_count && !diag_count);
  assert(n12_key_tx_bridge(record)==1 && can_byte==0);
  return 0;
 }
 /* UART unavailable; startup/INFO still operate with fresh CAN and stock gate. */
 mode=1;marker=1;n12_trial_session_service();assert(!installed);
 marker=0;n12_trial_session_service();assert(installed && enabled && !session_active);
 assert(!n12_trial_rx(start,6));
 assert(n12_key_tx_bridge(record)==1 && !memcmp(sent,record,20));
 key(0x11,1000);assert(keys.gesture.mode && !media_count);
 assert(n12_key_tx_bridge(record)==1 && can_byte==0x20 && record[15]==0);
 assert(n12_key_tx_bridge(text1)==1 && !memcmp(sent+12,"TripCom",7) && text1[12]=='A');
 assert(n12_key_tx_bridge(text2)==1 && !memcmp(sent+12,"puter  ",7) && text2[12]=='B');
 assert(n12_key_tx_bridge(other)==1 && !memcmp(sent,other,20));
 key(0x13,100);assert(keys.pulse==1);
 assert(n12_key_tx_bridge(text1)==1 && !memcmp(sent+12,"TripCom",7));
 assert(n12_key_tx_bridge(text2)==1 && !memcmp(sent+12,"puter  ",7));
 /* A live stock INFO bit must not affect our independent payload. */
 can_ok=0;record[15]=8;assert(!n12_key_tx_bridge(record) && !keys.accepted && can_byte==0xa8);
 record[15]=0x90;can_ok=0;
 assert(!n12_key_tx_bridge(record) && !keys.accepted && can_byte==0xa8 && record[15]==0x90);
 record[15]=0;
 assert(!n12_key_tx_bridge(record) && !keys.accepted && can_byte==0xa8);
 can_ok=1;assert(n12_key_tx_bridge(record)==1 && keys.accepted && can_byte==0xa8 && record[15]==0);
 assert(!memcmp(sent+11,(uint8_t[]){0x80,0,0,0,0xa8,0,0,0},8));
 advance(200);n12_trial_session_service();assert(keys.gap && !keys.pulse);
 assert(n12_key_tx_bridge(record)==1 && can_byte==0xa0 && keys.accepted);
 advance(200);n12_trial_session_service();assert(!keys.gap);
 assert(n12_key_tx_bridge(record)==1 && can_byte==0x20);
 assert(n12_key_tx_bridge(text1)==1 && !memcmp(sent+12,"TripCom",7));
 assert(n12_key_tx_bridge(text2)==1 && !memcmp(sent+12,"puter  ",7));
 /* RX shape and real qualified target polling. */
 mode=2;
 assert(!n12_trial_rx(start,7));
 alt=1;assert(!n12_trial_rx(start,6));alt=0;
 assert(n12_trial_rx(start,6) && session_active);
 uint8_t r[20]={1,2};r[10]=8;n12_v0113_observe_record(r);
 n12_trial_session_service();assert(uart_count==1);
 alt=1;n12_trial_session_service();assert(!session_active && enabled && keys.gesture.mode);
 alt=0;frame401();
 key(0x11,1000);assert(keys.gesture.mode && !short_mode_pending && !media_count);
 frame401();
 key(0x13,100);key(0x13,100);assert(keys.pulse==1 && keys.pending==1);
 key(0x11,100);assert(!keys.gesture.mode && !keys.pulse && !keys.pending && !keys.gap && !keys.accepted);
 assert(!short_mode_pending && !media_count && !stock_count);
 assert(n12_key_tx_bridge(record)==1 && !memcmp(sent,record,20));
 assert(n12_key_tx_bridge(text1)==1 && !memcmp(sent,text1,20));
 assert(n12_key_tx_bridge(text2)==1 && !memcmp(sent,text2,20));
 /* After exiting, the next PREV/NEXT go directly to the stock owner. */
 callback(0x13,1);assert(stock_count==1 && stock_raw==0x13 && stock_marker==1);
 callback(0x13,0);assert(stock_count==2 && stock_raw==0x13 && stock_marker==0);
 key(0x12,100);assert(stock_count==4 && stock_raw==0x12 && stock_marker==0);
 assert(!keys.pulse && !keys.pending);
 /* No UART space: no partially dispatched short MODE. Retry with room. */
 key(0x11,100);assert(short_mode_pending);
 queue.write=250;n12_trial_session_service();assert(!media_count && short_mode_pending);
 queue.read=250;n12_trial_session_service();
 assert(media_count==2 && media_log[0]==0x11 && !media_log[1] && !short_mode_pending);
 advance(2000);n12_trial_session_service();assert(installed && enabled);
 cf=0;n12_trial_session_service();assert(!installed && !enabled);
 cf=1;n12_trial_session_service();assert(installed && enabled);
 /* RESET and idle expiry are independent of center-text ownership. */
 key(0x11,1000);assert(keys.gesture.mode);
 frame401();key(0x12,1000);assert(keys.pulse==2);
 assert(n12_key_tx_bridge(text1)==1 && !memcmp(sent+12,"TripCom",7));
 assert(n12_key_tx_bridge(text2)==1 && !memcmp(sent+12,"puter  ",7));
 assert(n12_key_tx_bridge(record)==1 && can_byte==0xa8);
 advance(1500);frame401();n12_trial_session_service();assert(keys.gap);
 assert(n12_key_tx_bridge(record)==1 && can_byte==0xa0);
 advance(8499);frame401();n12_trial_session_service();assert(keys.gesture.mode);
 assert(n12_key_tx_bridge(text1)==1 && !memcmp(sent+12,"TripCom",7));
 advance(1);n12_trial_session_service();assert(!keys.gesture.mode);
 assert(n12_key_tx_bridge(text1)==1 && !memcmp(sent,text1,20));
 assert(n12_key_tx_bridge(text2)==1 && !memcmp(sent,text2,20));
 key(0x11,1000);assert(keys.gesture.mode);
 assert(n12_key_tx_bridge(text1)==1 && !memcmp(sent+12,"TripCom",7));
 cf=0;n12_trial_session_service();assert(!installed && !enabled);
 assert(n12_key_tx_bridge(record)==1 && !memcmp(sent,record,20));
 assert(n12_key_tx_bridge(text1)==1 && !memcmp(sent,text1,20));
 assert(n12_key_tx_bridge(text2)==1 && !memcmp(sent,text2,20));
 assert(can_count==29);
 /* Diagnostic frames exercise the real target UART function and FC encoding. */
 assert(n12_trial_rx(start,6) && session_active);
 diag_page=0;diag_at=n12_v0113_ticks;
 unsigned before=diag_count;
 for(unsigned i=0;i<8;i++)n12_key_diag[i]=0x10203040u+i;
 for(unsigned i=0;i<2;i++)for(unsigned k=0;k<8;k++)n12_info_trace[i][k]=(uint8_t)(0x50+8*i+k);
 advance(499);n12_trial_session_service();assert(diag_count==before);
 advance(1);queue.write=1;n12_trial_session_service();assert(diag_count==before && !diag_page);
 queue.read=1;diag_ok=0;n12_trial_session_service();assert(diag_count==before && !diag_page);
 diag_ok=1;
 for(unsigned page=0;page<6;page++){
  assert(n12_trial_session_keepalive(1,1));
  n12_trial_session_service();
  assert(diag_count==before+page+1 && last_diag[6]==0x89+page && diag_page==(page+1)%6);
  if(page<4){
   for(unsigned i=0;i<2;i++)for(unsigned k=0;k<4;k++)
    assert(last_diag[8+4*i+k]==(uint8_t)(n12_key_diag[2*page+i]>>(8*k)));
  }else assert(!memcmp(last_diag+8,n12_info_trace[page-4],8));
  n12_trial_session_service();assert(diag_count==before+page+1);
  advance(500);
 }
 n12_trial_session_stop();n12_trial_session_service();assert(diag_count==before+6);
 return 0;
}
