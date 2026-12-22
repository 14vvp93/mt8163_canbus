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
static uint8_t lcd292[20]={0x92,2,0,0,0,0,0,0,8,0,0,0,0,0,0,0x20};
static N12V0113TxView queue={0x20001008u,0,0,256};
static unsigned installed,uart_count,media_count,can_count,stock_count,diag_count;
static uint8_t stock_raw,stock_marker;
static uint8_t media_log[4],can_byte,sent[20];
static int can_ok=1,text_fail;
static uint8_t last28[20],last_text[2][20];
static unsigned text_count[2];
static unsigned group292_count;
static uint32_t can_order;
static uint8_t last292[20];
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
 case 0x200004dcu:return lcd292;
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
int n12_target_test_can(const uint8_t *p){
 can_count++;can_order=(can_order<<8)|p[0];memcpy(sent,p,20);
 if(p[0]==0x8f){can_byte=p[15];memcpy(last28,p,20);}
 if(p[0]==0x90 || p[0]==0x91){unsigned i=p[0]-0x90;text_count[i]++;memcpy(last_text[i],p,20);if(text_fail==p[0])return 0;}
 if(p[0]==0x92){group292_count++;memcpy(last292,p,20);if(text_fail==0x92)return 0;}
 return can_ok;
}
int n12_v0113_stock_enqueue(volatile N12V0113TxView *u,const uint8_t *p,unsigned n){
 assert(u==&queue && n==BK_WIRE_SIZE && p[0]==0xfc && p[1]==16 && p[2]==0xb1);
 assert(p[3]=='B' && p[4]=='K' && p[5]==1);
 uint8_t sum=0;for(unsigned i=1;i<16;i++)sum+=p[i];assert(p[16]==sum);
 if((p[6]&127)>=9){
  assert(p[6]>=0x89 && p[6]<=0x8e && !p[7]);
  diag_count++;return 1;
 }
 uart_count++;return 1;
}
static void frame401(void){
 uint8_t r[20]={1,4};r[10]=1;n12_v0113_observe_record(r);
}
static void advance(uint32_t ticks){n12_v0113_ticks+=ticks;}
static void key(uint8_t raw,uint32_t duration){
 callback(raw,1);
 while(duration>100u){advance(100);n12_trial_session_service();duration-=100u;}
 advance(duration);callback(raw,0);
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
 /* Autonomous ownership, live keys, release, and telemetry independence. */
 mode=1;marker=1;n12_trial_session_service();assert(!installed);
 marker=0;n12_trial_session_service();assert(installed && enabled);
 assert(!n12_trial_rx(start,6));
 memcpy(text1+12,"    Hel",7);memcpy(text2+12,"lo   \0\0",7);
 can_ok=0;assert(n12_key_tx_bridge(record)==0 && !startup);can_ok=1;
 assert(n12_key_tx_bridge(record)==1 && can_byte==0x20 && sent[18]==0 && startup==1);
 assert(n12_key_tx_bridge(text1)==1 && !memcmp(sent,text1,20));
 assert(n12_key_tx_bridge(text2)==1 && !memcmp(sent,text2,20));
 advance(149);n12_trial_session_service();assert(startup==1);
 advance(1);n12_trial_session_service();assert(startup==2 && (can_order&0xffffu)==0x9091u);
 assert(!memcmp(last_text[0]+12,"       ",7) && !memcmp(last_text[1]+12,"     \0\0",7));
 assert(n12_key_tx_bridge(record)==1 && can_byte==0xa0);
 assert(n12_key_tx_bridge(text1)==1 && !memcmp(sent+12,"       ",7));
 text1[12]='X';assert(n12_key_tx_bridge(text1)==1 && !memcmp(sent,text1,20));
 assert(n12_key_tx_bridge(lcd292)==1 && group292_count==1);
 callback(0x11,1);advance(1000);n12_trial_session_service();
 assert(keys.gesture.mode && !info.owner && group292_count==2);
 assert((can_order&0xffffffu)==0x909192u);
 advance(399);n12_trial_session_service();assert(!info.owner && group292_count==2);
 advance(1);n12_trial_session_service();assert(info.owner && can_byte==0x20 && can_order==0x9091928fu);
 callback(0x11,0);
 assert(text_owner==7 && !memcmp(last_text[1]+12,"     \0\0",7));
 unsigned before_can=can_count;
 assert(n12_key_tx_bridge(record)==1 && can_count==before_can);
 assert(group292_count==3 && !memcmp(last292,lcd292,20));
 assert(n12_key_tx_bridge(lcd292)==1 && can_count==before_can);
 /* Different descriptor address or changed payload must never be suppressed. */
 assert(n12_key_tx_bridge(other)==1 && can_count==before_can+1);
 lcd292[15]=0x21;assert(n12_key_tx_bridge(lcd292)==1 && sent[15]==0x21);lcd292[15]=0x20;
 callback(0x13,1);advance(212);n12_trial_session_service();
 assert(info.high && can_byte==0x28 && last28[18]==0x10);
 for(unsigned i=0;i<9;i++){advance(212);n12_trial_session_service();assert(can_byte==0x28);}
 text_fail=0x92;
 callback(0x13,0);advance(212);n12_trial_session_service();assert(!info.high && can_byte==0x20 && !(text_owner&4u));
 text_fail=0;before_can=can_count;
 assert(n12_key_tx_bridge(lcd292)==1 && can_count==before_can+1);
 advance(212);n12_trial_session_service();assert(text_owner&4u);
 callback(0x12,1);callback(0x12,0);advance(212);n12_trial_session_service();
 assert(info.high && can_byte==0x30 && last28[18]==8);
 advance(212);n12_trial_session_service();assert(!info.high && can_byte==0x20);
 key(0x11,100);n12_trial_session_service();assert(!keys.gesture.mode && !info.owner && can_byte==0xa0);
 assert(n12_key_tx_bridge(text1)==1 && !memcmp(sent,text1,20));
 assert(n12_key_tx_bridge(other)==1 && !memcmp(sent,other,20));
 assert(n12_key_tx_bridge(lcd292)==1 && !memcmp(sent,lcd292,20));
 mode=2;assert(!n12_trial_rx(start,7));assert(n12_trial_rx(start,6));
 uint8_t r[20]={1,2};r[10]=8;n12_v0113_observe_record(r);
 n12_trial_session_service();assert(uart_count==1 && !diag_count);
 alt=1;n12_trial_session_service();assert(!session_active && enabled);alt=0;
 cf=0;n12_trial_session_service();assert(!installed && !enabled && !info.owner);
 frame401();assert(n12_v0113_radio_fresh());
 advance(499);assert(n12_v0113_radio_fresh());
 advance(1);assert(!n12_v0113_radio_fresh());
 frame401();assert(n12_v0113_radio_fresh());
 /* Isolated cadence, rejection, gate loss and wrap tests. */
 radio_active=0;unsigned count=can_count;
 radio_service(0xfffffff0u,1);
 assert(can_count==count+1 && sent[0]==0x0c && sent[1]==5 && sent[8]==3 && sent[11]==0x11 && sent[12]==2 && sent[13]==0);
 radio_service(603u,1);assert(can_count==count+1);
 radio_service(604u,1);assert(can_count==count+2);
 radio_service(605u,0);radio_service(606u,1);assert(can_count==count+3);
 can_ok=0;radio_service(1226u,1);assert(can_count==count+4);
 radio_service(1245u,1);assert(can_count==count+4);
 can_ok=1;radio_service(1246u,1);assert(can_count==count+5);
 return 0;
}
