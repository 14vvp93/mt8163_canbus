#include <assert.h>
#include <stdio.h>
#include "n12_registers.h"
typedef struct {uint32_t ctrl,sts,btr,uart;unsigned writes;uint32_t filter[18],uart_regs[6],timer[12];} Mock;
static uint32_t *reg(Mock*m,uintptr_t a){
 switch(a){
 case N12_CAN_BASE:return &m->ctrl;
 case N12_CAN_BASE+4:return &m->sts;
 case N12_CAN_BASE+0x1c:return &m->btr;
 case N12_UART_BASE+0xc:return &m->uart;
 default:if(a>=N12_UART_BASE&&a<=N12_UART_BASE+0x14)return &m->uart_regs[(a-N12_UART_BASE)/4];if(a>=N12_TIM_BASE&&a<=N12_TIM_BASE+0x2c)return &m->timer[(a-N12_TIM_BASE)/4];if(a>=N12_CAN_BASE+0x200&&a<=N12_CAN_BASE+0x244)return &m->filter[(a-N12_CAN_BASE-0x200)/4];assert(0);return 0;
 }
}
static uint32_t rd(void*p,uintptr_t a){return *reg(p,a);}
static void wr(void*p,uintptr_t a,uint32_t v){Mock*m=p;*reg(m,a)=v;m->writes++;}
int main(void){
 Mock m={.ctrl=0x102,.uart=0x202c};N12Bus b={&m,rd,wr};
 n12_reg_can_request(&b,1);assert(m.ctrl==0x101);
 for(unsigned i=0;i<4;i++){m.sts=i;assert(n12_reg_can_ack(&b)==(i<2?(int)i:-1));}
 assert(!n12_reg_can_silent(&b,0x803c0007u));
 m.sts=1;assert(!n12_reg_can_silent(&b,0x003c0007u));assert(m.writes==1);
 assert(n12_reg_can_silent(&b,0x803c0007u));assert(m.btr==0x803c0007u);
 n12_reg_can_request(&b,0);assert(m.ctrl==0x100);
 n12_reg_uart_txe(&b,1);assert(m.uart==0x20ac);
 n12_reg_uart_txe(&b,0);assert(m.uart==0x202c);
 m.sts=0;unsigned before=m.writes;assert(!n12_reg_can_filter(&b));assert(m.writes==before);
 m.sts=1;m.filter[7]=0xffff;assert(n12_reg_can_filter(&b));
 assert(m.filter[0]==0&&m.filter[3]==1&&m.filter[7]==1);
 assert(m.filter[16]==0&&m.filter[17]==6);
 n12_reg_uart_prepare(&b);
 assert(m.uart==0&&m.uart_regs[2]==1875&&m.uart_regs[4]==0&&m.uart_regs[5]==0);
 n12_reg_timer_prepare(&b);
 assert(m.timer[0]==0&&m.timer[3]==0&&m.timer[10]==359&&m.timer[11]==99);
 assert(m.timer[5]==1&&m.timer[4]==0xfffffffeu);
 puts("N12 register mock tests passed");
}
