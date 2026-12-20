/* Exercises the actual observer, packet encoder/scheduler and session together.
 * No fixed-address access: only the stock TX descriptor/queue is mocked. */
#include <assert.h>
#include <string.h>
#include "v0113_session.c"
static N12V0113TxView queue={0x20001008u,0,0,256};
static int accept=1;
static unsigned attempts,sent;
static uint8_t wire[BK_WIRE_SIZE];
static int push(void *user,const uint8_t *p,size_t n){
 assert(user==&queue && n==sizeof wire);
 attempts++;
 if(!accept)return 0;
 memcpy(wire,p,n);sent++;return 1;
}
int n12_v0113_uart_trial(int q,const uint32_t limits[9],int negotiated,uint8_t cmd){
 return n12_v0113_foreground(q,&queue,limits,negotiated,cmd,push,&queue);
}
void n12_key_autonomous_service(void){}
static void sample(void){
 uint8_t r[20]={1,2};
 r[10]=8;r[11]=1;r[12]=2;
 n12_v0113_observe_record(r);
}
int main(void){
 uint8_t control[]={7,0xb0,'B','K',1,1};
 sample();session_poll(1,2);assert(!sent);
 assert(n12_trial_control_record(control,6,2,1));
 sample();
 queue.write=19;session_poll(1,2);assert(!attempts);
 queue.read=19;accept=0;session_poll(1,2);assert(attempts==1 && !sent);
 accept=1;session_poll(1,2);assert(sent==1 && wire[0]==0xfc && wire[2]==0xb1 && wire[6]==0x80 && wire[7]==0);
 n12_v0113_ticks=99;session_poll(1,2);assert(sent==1);
 n12_v0113_ticks=100;session_poll(1,2);assert(sent==2 && wire[7]==1);
 n12_v0113_ticks=501;session_poll(1,2);assert(sent==3 && wire[6]==0 && wire[7]==2);
 control[5]=2;assert(n12_trial_control_record(control,6,2,1));
 n12_v0113_ticks=3500;session_poll(1,2);assert(session_active);
 n12_v0113_ticks=3501;session_poll(1,2);assert(!session_active);
 control[5]=1;assert(n12_trial_control_record(control,6,2,1));
 sample();queue.capacity=255;session_poll(1,2);assert(!session_active);
 queue.capacity=256;session_poll(1,2);assert(!session_active);
 assert(n12_trial_control_record(control,6,2,1));
 sample();session_poll(1,2);assert(sent==4 && wire[7]==0);
 session_poll(0,2);assert(!session_active);
 assert(n12_trial_control_record(control,6,2,1));
 control[5]=3;assert(n12_trial_control_record(control,6,2,1));
 session_poll(1,2);assert(!session_active && sent==4);
 return 0;
}
