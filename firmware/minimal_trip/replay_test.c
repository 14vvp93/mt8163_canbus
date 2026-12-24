#include "runtime.c"
#include "replay.c"
#include "replay_wire.c"
#include "replay_tx.c"
#include "replay_control.c"
#include <assert.h>
int main(void)
{
 mtf_runtime r={0};
 replay_tx p={0};
 replay_wire w={.op=RW_START,.len=2,.data={1,0}};
 assert(!replay_command(&p,&r,&w,0));
 replay_frame f={.id=0x28f,.len=8,.data={0x80,0,0,0,0x20,0,0,0}};
 assert(replay_add(&p.schedule,&f));
 r.service.count=1;
 assert(!replay_command(&p,&r,&w,0));
 r.service.count=0;
 assert(replay_command(&p,&r,&w,0));
 assert(p.owned && p.schedule.running);
 w.op=RW_CLEAR;w.len=0;
 assert(!replay_command(&p,&r,&w,1));
 w.op=RW_STOP;
 assert(replay_command(&p,&r,&w,2));
 assert(!p.schedule.running);
 return 0;
}
