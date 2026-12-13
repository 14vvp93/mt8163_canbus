#include "n12_lcd_service.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 N12LcdService s={0};
 N12LcdFrames base={0};
 N12LcdOutput out={0};
 const uint8_t aux[]={12,6,2};
 assert(n12_lcd_text(&s.lcd,(const uint8_t*)"MAZDA",5));
 for(unsigned j=0;j<8;j++){base.control[j]=0xa0;base.first[j]=0xb0;base.second[j]=0xc0;base.extra[j]=0xd0;}
 for(unsigned j=0;j<14;j++){base.spi[j]=0xe0;base.segments[j]=0x55;base.indicators[j]=0x33;}
 const unsigned ids[]={0,0x290,0,0x291,0,0x292,0,0x28f,0,0};
 const uint8_t cmds[]={0x49,0x80,0x90,0,0x80,0x90,0,0x80,0x90,0};
 unsigned can_count=0,spi_count=0;
 for(unsigned now=1;now<=110000;now++){
  int e10=now%10==0,e50=now%50==0;
  unsigned phase10=e10?(now/10-1)%10:0,phase50=e50?(now/50-1)%11:10;
  unsigned id=e10?ids[phase10]:0;
  int spi=e50&&phase50<10;
  unsigned mask=n12_lcd_service_event(&s,&base,aux,now,1,0,0,e10,e50,&out);
  assert(mask==((id?1u:0u)|(spi?2u:0u)));
  if(id){
   can_count++;assert(out.can_id==id);
   if(id==0x290)assert(out.can_data[0]==0xb0&&!memcmp(out.can_data+1,"MAZDA  ",7));
   if(id==0x291)assert(out.can_data[0]==0xc0&&!memcmp(out.can_data+1,"       ",7));
   if(id==0x292)assert(!memcmp(out.can_data,base.extra,8));
   if(id==0x28f)assert(!memcmp(out.can_data,base.control,8));
  }
  if(spi){
   spi_count++;assert(out.spi.wire[0]==cmds[phase50]);
   if(phase50==0)assert(out.spi.length==4&&!memcmp(out.spi.wire+1,aux,3));
   else if(cmds[phase50]==0x80)assert(!memcmp(out.spi.wire+1,"MAZDA       ",12));
   else if(cmds[phase50]==0x90)assert(!memcmp(out.spi.wire+1,base.indicators,14));
   else assert(!memcmp(out.spi.wire+1,base.segments,14));
  }
 }
 assert(can_count==4400&&spi_count==2000);
 /* Mode byte inhibits without consuming either phase. */
 for(unsigned m=0;m<256;m++){
  s.can.phase=1;s.spi.phase=1;
  unsigned mask=n12_lcd_service_event(&s,&base,aux,110001+m,1,0,(uint8_t)m,1,1,&out);
  assert(mask==(m<128?3u:0u));
  assert(s.can.phase==(m<128?2:1)&&s.spi.phase==(m<128?2:1));
 }
 /* Raw-record validation; retain ordered airflow history. */
 n12_lcd_service_loss(&s);
 n12_lcd_input_seed(&s.input,0x22);
 uint8_t rec[20]={0xa0,2};rec[10]=4;rec[11]=0x54;rec[12]=0x23;rec[13]=1;rec[14]=64;
 assert(n12_lcd_service_observe(&s,rec,20,120000,120000,1));
 rec[13]=0;
 assert(n12_lcd_service_observe(&s,rec,20,120001,120001,1));
 assert(s.input.a1==0xaf);
 for(unsigned j=0;j<4;j++){
  const unsigned offsets[]={2,3,8,9};rec[offsets[j]]=1;
  assert(!n12_lcd_service_observe(&s,rec,20,120002,120002,1));
  rec[offsets[j]]=0;
 }
 assert(!n12_lcd_service_observe(&s,rec,19,120002,120002,1));
 assert(!n12_lcd_service_observe(&s,rec,20,120002,120002,0));
 assert(n12_info_start(&s.lcd.info,120002,0,1));
 s.can.phase=7;s.spi.phase=2;
 assert(n12_lcd_service_event(&s,&base,aux,120003,1,1,0,1,1,&out)==3);
 assert(out.layers==3&&out.can_id==0x28f&&(out.can_data[4]&8)&&out.spi.wire[0]==0x90);
 assert(n12_lcd_service_event(&s,&base,0,120004,1,1,0,1,1,&out)==0);
 assert(s.can.phase==9&&!s.spi.phase);
 n12_lcd_service_loss(&s);
 assert(!s.input.a1_valid&&!s.input.climate_seen&&!s.lcd.info.duration&&!s.can.phase&&!s.spi.phase&&s.lcd.enabled);
 /* Requalify with fresh samples but don't invent retained A1 bits. */
 assert(n12_lcd_service_observe(&s,rec,20,120005,120005,1));
 s.can.phase=1;s.spi.phase=2;
 assert(n12_lcd_service_event(&s,&base,aux,120005,1,1,0,1,1,&out)==3&&out.layers==2);
 assert(n12_lcd_service_event(&s,&base,aux,122006,1,1,0,0,0,&out)==0&&!s.input.climate_seen);
 assert(n12_info_start(&s.lcd.info,122006,1,1));
 assert(n12_lcd_service_event(&s,&base,aux,122007,0,1,0,1,1,&out)==0);
 assert(!s.can.phase&&!s.spi.phase&&!s.lcd.info.duration);
 /* Wrap and no-event gate loss. */
 n12_lcd_input_seed(&s.input,0);
 assert(n12_lcd_service_observe(&s,rec,20,UINT32_MAX-20,UINT32_MAX-20,1));
 assert(n12_info_start(&s.lcd.info,UINT32_MAX-20,0,1));
 s.can.phase=7;s.spi.phase=1;
 assert(n12_lcd_service_event(&s,&base,aux,10,1,1,0,1,1,&out)==3&&out.layers==3&&(out.can_data[4]&8));
 assert(!n12_lcd_service_event(&s,&base,aux,11,1,0,0,0,0,&out)&&!s.lcd.info.duration);
 assert(!n12_lcd_service_event(&s,&base,aux,2000,1,1,0,0,0,&out)&&!s.input.climate_seen);
 /* Direct output and legacy value API agree, including mutable INFO
  * state, wraparound and all text lengths. Base remains immutable. */
 for(unsigned len=0;len<=12;len++)for(unsigned flags=0;flags<256;flags++)
 for(unsigned gate=0;gate<2;gate++){
  N12Lcd a={0},c;
  N12LcdFrames original=base,actual,expected;
  assert(n12_lcd_text(&a,(const uint8_t*)"MAZDA 3 TEST",len));
  n12_lcd_control(&a,(uint8_t)flags,flags&1u);
  assert(n12_info_start(&a.info,UINT32_MAX-20,0,1));
  c=a;
  expected=n12_lcd_snapshot(&a,&base,10,(int)gate);
  n12_lcd_snapshot_into(&c,&base,&actual,10,(int)gate);
  assert(!memcmp(&actual,&expected,sizeof actual));
  assert(a.info.duration==c.info.duration);
  assert(!memcmp(&base,&original,sizeof base));
 }
 /* Text-only disable restores the latest base, not the base present
  * when text was enabled. Climate/control/INFO layers stay independent. */
 for(unsigned len=0;len<=12;len++)for(unsigned pattern=0;pattern<256;pattern++){
  N12LcdService z={0};N12LcdFrames fresh,plain,custom,restored;
  memset(&fresh,(int)pattern,sizeof fresh);
  n12_lcd_input_seed(&z.input,0x22);
  uint8_t d[4]={0x54,0x22,1,0x20};
  assert(n12_lcd_input_observe(&z.input,0x2a0,d,4,100,100));
  n12_lcd_control(&z.lcd,0x40,1);
  assert(n12_info_start(&z.lcd.info,100,0,1));
  unsigned layers;
  assert(n12_lcd_compose(&z.lcd,&z.input,&fresh,&plain,101,1,1,&layers)&&layers==3);
  assert(n12_lcd_text(&z.lcd,(const uint8_t*)"MAZDA 3 TEST",len));
  assert(n12_lcd_compose(&z.lcd,&z.input,&fresh,&custom,101,1,1,&layers)&&layers==3);
  assert(!memcmp(custom.control,plain.control,8)&&!memcmp(custom.extra,plain.extra,8));
  assert(!memcmp(custom.segments,plain.segments,14)&&!memcmp(custom.indicators,plain.indicators,14));
  assert(custom.first[0]==plain.first[0]&&custom.second[0]==plain.second[0]);
  assert(!memcmp(custom.spi+12,plain.spi+12,2));
  for(unsigned j=0;j<14;j++){
   uint8_t expected=j<len?(uint8_t)"MAZDA 3 TEST"[j]:32;
   assert((j<7?custom.first[j+1]:custom.second[j-6])==expected);
   if(j<12)assert(custom.spi[j]==expected);
  }
  fresh.first[1]^=0xff;fresh.second[1]^=0xff;fresh.spi[0]^=0xff;
  n12_lcd_text_disable(&z.lcd);
  assert(!z.lcd.enabled&&z.lcd.flags_valid&&z.lcd.info.duration);
  assert(n12_lcd_compose(&z.lcd,&z.input,&fresh,&restored,102,1,1,&layers)&&layers==3);
  assert(!memcmp(restored.first,fresh.first,8)&&!memcmp(restored.second,fresh.second,8));
  assert(!memcmp(restored.spi,fresh.spi,14));
  assert(!memcmp(restored.control,plain.control,8)&&!memcmp(restored.indicators,plain.indicators,14));
  assert(!memcmp(restored.segments,plain.segments,14));
 }
 printf("LCD service: 110000 tick cases, %u CAN and %u SPI candidates, qualification and loss passed; state %zu bytes\n",can_count,spi_count,sizeof s);
}
