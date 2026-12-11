#ifndef N12_INFO_H
#define N12_INFO_H
#include <stdint.h>
/* Experimental timing, no hardware access. Caller supplies fresh gate. */
typedef struct {uint32_t start; uint16_t duration;} N12Info;
static inline void n12_info_cancel(N12Info *p){p->duration=0;}
static inline int n12_info_step(N12Info *p,uint32_t now,int gate){
 if(!gate || (uint32_t)(now-p->start)>=p->duration)n12_info_cancel(p);
 return p->duration!=0;
}
static inline int n12_info_start(N12Info *p,uint32_t now,int reset,int gate){
 if(!gate){n12_info_cancel(p);return 0;}
 if(n12_info_step(p,now,gate))return 0;
 p->start=now;p->duration=reset?1500:200;return 1;
}
static inline uint8_t n12_info_byte(N12Info *p,uint8_t original,uint32_t now,int gate){
 int pressed=n12_info_step(p,now,gate);
 return !gate?original:pressed?(uint8_t)(original|8u):(uint8_t)(original&~8u);
}
#endif
