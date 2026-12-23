/* Include after runtime.c and replay.c. */
typedef struct {
 replay_state schedule;
 bool owned,releasing;
 uint32_t release_since;
} replay_tx;
bool replay_take(replay_tx *p,mtf_runtime *r,uint32_t now)
{
 if(p->owned || r->tx.pending || r->service.count || r->radio_pending ||
    r->radio_phase<3 || r->service.dis_phase<2) return false;
 if(!replay_start(&p->schedule,now)) return false;
 p->owned=true;p->releasing=false;
 return true;
}
void replay_tx_step(replay_tx *p,mtf_runtime *r,uint32_t now)
{
 if(!p->owned) return;
 can_tx *t=&r->tx;
 static const uint8_t release[8]={0x80,0,0,0,0xa0,0,0,0};
 if(p->schedule.running){
  const replay_frame *f=replay_due(&p->schedule,now);
  if(f){
   bool pending=t->pending;
   bool ok=mtf_can_send(t,f->id,f->data,f->len,now);
   if(ok || (pending && !t->pending)) replay_ack(&p->schedule,ok);
   return;
  }
  if(p->schedule.running) return;
 }
 if(!p->releasing){
  if(t->pending){
   if(!t->aborting){t->io->write(t->io->ctx,8,0x80u);t->aborting=true;}
   (void)mtf_can_send(t,0x28f,release,8,now);
   return;
  }
  p->releasing=true;p->release_since=now;
 }
 bool pending=t->pending;
 bool ok=mtf_can_send(t,0x28f,release,8,now);
 if(t->pending) return;
 if(!ok && !pending && now-p->release_since<20u) return;
 /* Restore a fresh normal LCD group, not a stale held key. */
 r->service=(mtf_service){.dis_phase=2};
 r->keys=(mtf_keys){0};
 r->head=r->count=0;
 r->sample_due=r->radio_due=now;
 p->owned=p->releasing=false;
}
