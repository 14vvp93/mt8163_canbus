#include "v0113_state.h"
#include "v0113_target_io.h"
extern int n12_v0113_uart_trial(int,const uint32_t[9],int,uint8_t);
extern void n12_key_autonomous_service(void);
#ifndef N12_FUNCTIONAL_TRIAL
#define N12_FUNCTIONAL_TRIAL 0
#endif
/* Compile-time trial profile plus live stock descriptor checks. Neither profile
 * is authorized for installation. B0/B1 remain candidate command IDs. */
static int target_qualified(void){
 if(!N12_FUNCTIONAL_TRIAL)return 0;
 volatile N12V0113TxView *q=N12_RAM(N12V0113TxView,0x20000cfcu);
 return !*N12_RAM(uint8_t,0x200003b6u) &&
 q->backing==0x20001008u && q->capacity==256u &&
 q->read<256u && q->write<256u;
}
static int target_mode(void){return *N12_RAM(uint8_t,0x20000504u);}
static unsigned session_active;
static uint8_t session_command;
static uint32_t session_last_contact;
#define SESSION_TIMEOUT 3000u
static uint32_t session_limits[9];
#if !defined(N12_TARGET_TEST) && !defined(N12_SESSION_HOST_TEST)
extern volatile uint32_t n12_key_diag[8];
extern uint8_t n12_info_trace[2][8];
static uint32_t diag_at;
static uint8_t diag_page;
static void diag_poll(void){
 uint32_t now=n12_v0113_ticks;
 if((uint32_t)(now-diag_at)<500u)return;
 volatile N12V0113TxView *q=N12_RAM(N12V0113TxView,0x20000cfcu);
 if(((q->read-q->write-1u)&255u)<36u)return;
 uint8_t body[13]={'B','K',1,(uint8_t)(0x89u+diag_page),0};
 if(diag_page>=4){for(unsigned i=0;i<8;i++)body[5+i]=n12_info_trace[diag_page-4][i];}
 else for(unsigned i=0;i<2;i++){
  uint32_t v=n12_key_diag[2u*diag_page+i];
  for(unsigned k=0;k<4;k++)body[5+4*i+k]=(uint8_t)(v>>(8*k));
 }
 if(N12_STOCK_SEND(0xb1,body,13)==1){diag_at=now;diag_page=(diag_page+1u)%6u;}
}
#endif
void n12_trial_session_stop(void){
  session_active=0;
  n12_v0113_stop();
}
int n12_trial_session_start(int qualified,int negotiated,uint8_t cmd,const uint32_t limits[9]){
  n12_trial_session_stop();
  if(!qualified || !negotiated || !limits)return 0;
  for(unsigned i=0;i<9;i++){
    if(!limits[i] || limits[i]>0x7fffffffu)return 0;
    session_limits[i]=limits[i];
  }
  session_command=cmd;
  n12_v0113_start();
  session_last_contact=n12_v0113_ticks;
  session_active=1;
  return 1;
}
int n12_trial_session_keepalive(int qualified,int negotiated){
  if(!session_active || !qualified || !negotiated || (uint32_t)(n12_v0113_ticks-session_last_contact)>=SESSION_TIMEOUT){
    n12_trial_session_stop();return 0;
  }
  session_last_contact=n12_v0113_ticks;
  return 1;
}
/* Full checksum-bearing candidate frame for host tests only. */
#ifdef N12_SESSION_HOST_TEST
static int valid_control(const uint8_t *p,unsigned n,int mode){
  if(!p || n!=7 || mode!=2)return 0;
  if(p[0]!=7 || p[1]!=0xb0 || p[2]!='B' || p[3]!='K' || p[4]!=1)return 0;
  unsigned sum=0;for(unsigned i=0;i<6;i++)sum+=p[i];
  if((uint8_t)sum!=p[6])return 0;
  return p[5]>=1 && p[5]<=3;
}
#endif
static int control_op(uint8_t op,int qualified){
  static const uint32_t limits[9]={500,2500,2000,2000,2000,2000,2000,2000,2000};
  switch(op){
    case 1:return n12_trial_session_start(qualified,1,0xb1,limits);
    case 2:return n12_trial_session_keepalive(qualified,1);
    case 3:n12_trial_session_stop();return 1;
    default:return 0;
  }
}
#ifdef N12_SESSION_HOST_TEST
int n12_trial_control(const uint8_t *p,unsigned n,int mode,int qualified){
  if(!qualified || mode!=2){if(session_active)n12_trial_session_stop();return 0;}
  return valid_control(p,n,mode) && control_op(p[5],qualified);
}
#endif
/* Stock mode-2 parser has already checked SUM and removed it. At 08003572
 * r0 points at LEN,CMD,payload and r1 is the dequeued record size (6). */
int n12_trial_control_record(const uint8_t *p,unsigned n,int mode,int qualified){
  if(!qualified || mode!=2){if(session_active)n12_trial_session_stop();return 0;}
  if(!p || n!=6 || p[0]!=7 || p[1]!=0xb0 || p[2]!='B' || p[3]!='K' || p[4]!=1)return 0;
  return control_op(p[5],qualified);
}
int n12_trial_rx(const uint8_t *p,unsigned n){
  return n12_trial_control_record(p,n,target_mode(),target_qualified());
}
static int session_check(int qualified,int mode){
  if(!session_active)return 0;
  if(!qualified || mode!=2){n12_trial_session_stop();return 0;}
  return 1;
}
static void session_poll(int qualified,int mode){
  if(!session_check(qualified,mode))return;
  if((uint32_t)(n12_v0113_ticks-session_last_contact)>=SESSION_TIMEOUT){n12_trial_session_stop();return;}
  if(!n12_v0113_service()){n12_trial_session_stop();return;}
  (void)n12_v0113_uart_trial(1,session_limits,1,session_command);
  #if !defined(N12_TARGET_TEST) && !defined(N12_SESSION_HOST_TEST)
  if(N12_FUNCTIONAL_TRIAL)diag_poll();
#endif
  uint32_t now;
  if(!n12_v0113_context(&now))n12_trial_session_stop();
}
void n12_trial_session_service(void){
  n12_key_autonomous_service();
  session_poll(target_qualified(),target_mode());
}
