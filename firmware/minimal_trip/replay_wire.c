/* Include after replay.c. Wire: A5 5A opcode length payload CRC16 LE.
 * CRC-16/CCITT-FALSE covers opcode, length and payload. */
typedef struct { uint8_t phase,op,len,pos,data[13]; uint16_t crc,received; uint32_t last; } replay_wire;
enum { RW_CLEAR=1,RW_ADD=2,RW_START=3,RW_STOP=4,RW_HEARTBEAT=5,RW_STATUS=6 };
static uint16_t rw_crc(uint16_t crc,uint8_t b)
{
 crc^=(uint16_t)b<<8;
 for(unsigned i=0;i<8;i++) crc=(uint16_t)((crc<<1)^((crc&0x8000u)?0x1021u:0));
 return crc;
}
/* Return true only for a complete valid packet. */
bool rw_byte(replay_wire *w,uint8_t b,uint32_t now)
{
 if(now-w->last>100u) w->phase=0;
 w->last=now;
 switch(w->phase){
 case 0: if(b==0xa5) w->phase=1; break;
 case 1: w->phase=b==0x5a?2:b==0xa5?1:0; break;
 case 2: w->op=b;w->crc=rw_crc(0xffff,b);w->phase=3;break;
 case 3:
  w->len=b;w->pos=0;w->crc=rw_crc(w->crc,b);
  w->phase=b>sizeof(w->data)?0:b?4:5;break;
 case 4:
  w->data[w->pos++]=b;w->crc=rw_crc(w->crc,b);
  if(w->pos==w->len) w->phase=5;
  break;
 case 5: w->received=b;w->phase=6;break;
 case 6:
  w->phase=0;return (uint16_t)(w->received|((uint16_t)b<<8))==w->crc;
 default: w->phase=0;break;
 }
 return false;
}
/* START and STOP are deliberately handled by the mailbox owner. */
bool rw_load(replay_state *s,const replay_wire *w)
{
 if(w->op==RW_CLEAR && !w->len && !s->running){s->count=s->index=0;return true;}
 if(w->op!=RW_ADD || w->len!=13) return false;
 replay_frame f={.at=(uint16_t)(w->data[0]|(w->data[1]<<8)),
 .id=(uint16_t)(w->data[2]|(w->data[3]<<8)),.len=w->data[4]};
 for(unsigned i=0;i<8;i++) f.data[i]=w->data[5+i];
 return replay_add(s,&f);
}
