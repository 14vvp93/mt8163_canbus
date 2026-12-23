/* Include after replay_wire.c and replay_tx.c.
 * One command at a time; response is emitted by the UART owner. */
bool replay_command(replay_tx *p,mtf_runtime *r,const replay_wire *w,uint32_t now)
{
 switch(w->op){
 case RW_CLEAR:
 case RW_ADD:
  return !p->owned && rw_load(&p->schedule,w);
 case RW_START:
  if(w->len!=2 || p->schedule.count!=(uint16_t)(w->data[0]|(w->data[1]<<8))) return false;
  return replay_take(p,r,now);
 case RW_STOP:
  if(w->len) return false;
  replay_stop(&p->schedule);
  return true;
 case RW_HEARTBEAT:
  if(w->len || !p->schedule.running) return false;
  replay_heartbeat(&p->schedule,now);
  return true;
 case RW_STATUS:
  return w->len==0;
 default:
  return false;
 }
}
