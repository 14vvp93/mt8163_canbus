#include "n12_lcd.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 const unsigned src[]={4,5,2,3,1},dst[]={7,6,5,4,2};
 for(unsigned b=0;b<256;b++)for(unsigned c=0;c<256;c++)for(unsigned low=0;low<4;low++){
  unsigned expected=low;
  for(unsigned i=0;i<5;i++)if(b&(1u<<src[i]))expected|=1u<<dst[i];
  if((b&1)||(c&128))expected|=8;
  assert(n12_status43e(252|low,b,c)==expected);
 }
 const uint8_t text[]="MAZDA 3 BK!!";
 for(unsigned n=0;n<=12;n++){
  uint8_t a[8]={192},b[8]={135},s[14]={0};s[12]=42;s[13]=43;
  assert(n12_display_text(a,b,s,text,n));
  assert(a[0]==192&&b[0]==135&&s[12]==42&&s[13]==43);
  for(unsigned i=0;i<14;i++){
   unsigned expected=i<n?text[i]:32;
   assert((i<7?a[i+1]:b[i-6])==expected);
   if(i<12)assert(s[i]==expected);
  }
  uint8_t old[8];memcpy(old,a,8);
  assert(!n12_display_text(a,b,s,text,13));
  assert(!n12_display_text(a,b,s,(const uint8_t*)"A\n",2));
  assert(!memcmp(a,old,8));
 }
 /* Independent mapping from stock 2e60..2f22, 2ff4..30b8. */
 const unsigned source[]={0,1,2,3,4,5,5,6,6,7};
 const unsigned byte[]={0,0,0,0,0,4,7,4,7,7};
 const unsigned bit[]={6,5,4,2,1,4,2,3,4,3};
 for(unsigned flags=0;flags<256;flags++)for(unsigned initial=0;initial<256;initial++){
  uint8_t actual[8],expected[8];
  memset(actual,initial,8);memset(expected,initial,8);
  for(unsigned i=0;i<10;i++){
   unsigned mask=1u<<bit[i];
   if(flags&(1u<<source[i]))expected[byte[i]]|=mask;
   else expected[byte[i]]&=(uint8_t)~mask;
  }
  n12_display_control(actual,(uint8_t)flags);
  assert(!memcmp(actual,expected,8));
 }
 /* Literal one-hot oracle: LSLS #0x1a shifts bit 5 to N;
  * LSLS #0x19 shifts bit 6 to N. Record data starts at +11.
  */
 uint8_t onehot[8]={0};
 n12_display_control(onehot,0x20);
 assert(onehot[4]==0x10&&onehot[7]==0x04);
 n12_display_control(onehot,0x40);
 assert(onehot[4]==0x08&&onehot[7]==0x10);
 N12Lcd lcd={0};N12LcdFrames base={0};
 memset(&base,0x55,sizeof base);
 N12LcdFrames out=n12_lcd_snapshot(&lcd,&base,0,0);
 assert(!memcmp(&out,&base,sizeof base));
 assert(n12_lcd_text(&lcd,text,12));
 assert(n12_info_start(&lcd.info,100,0,1));
 out=n12_lcd_snapshot(&lcd,&base,100,1);
 assert(out.control[4]==(base.control[4]|8));
 assert(!memcmp(out.extra,base.extra,8));
 assert(!memcmp(out.segments,base.segments,14));
 assert(!memcmp(out.indicators,base.indicators,14));
 assert(sizeof out==74);
 assert(out.first[0]==base.first[0]&&out.second[0]==base.second[0]);
 assert(out.spi[12]==base.spi[12]&&out.spi[13]==base.spi[13]);
 assert(!memcmp(out.first+1,text,7));
 assert(!n12_lcd_text(&lcd,text,13));
 out=n12_lcd_snapshot(&lcd,&base,101,0);
 assert(!lcd.info.duration&&out.control[4]==base.control[4]);
 n12_lcd_clear(&lcd);
 out=n12_lcd_snapshot(&lcd,&base,102,0);
 assert(!memcmp(&out,&base,sizeof base));
 for(unsigned flags=0;flags<256;flags++){
  n12_lcd_control(&lcd,(uint8_t)flags,1);
  N12LcdFrames expected=base;
  n12_display_control(expected.control,(uint8_t)flags);
  out=n12_lcd_snapshot(&lcd,&base,200,0);
  assert(!memcmp(&out,&expected,sizeof out));
  assert(n12_info_start(&lcd.info,200,0,1));
  out=n12_lcd_snapshot(&lcd,&base,200,1);
  expected.control[4]|=8;
  assert(!memcmp(&out,&expected,sizeof out));
  out=n12_lcd_snapshot(&lcd,&base,400,1);
  expected.control[4]&=(uint8_t)~8u;
  assert(!memcmp(&out,&expected,sizeof out));
  n12_lcd_control(&lcd,255,0);
  out=n12_lcd_snapshot(&lcd,&base,401,0);
  assert(!memcmp(&out,&base,sizeof out));
  n12_lcd_control(&lcd,255,1);
  n12_lcd_clear(&lcd);
  out=n12_lcd_snapshot(&lcd,&base,402,0);
  assert(!memcmp(&out,&base,sizeof out));
 }
 N12LcdSchedule schedule={0};
 memset(base.first,0x90,8);memset(base.second,0x91,8);
 memset(base.extra,0x92,8);memset(base.control,0x8f,8);
 const uint16_t ids[]={0,0x290,0,0x291,0,0x292,0,0x28f,0,0};
 uint8_t data[8];
 for(unsigned i=0;i<10000;i++){
  memset(data,0xa5,8);
  uint16_t id=n12_lcd_schedule(&schedule,&base,1,data);
  assert(id==ids[i%10]);
  for(unsigned j=0;j<8;j++)assert(data[j]==(id?(id&255):0xa5));
 }
 for(unsigned phase=0;phase<10;phase++){
  for(unsigned i=0;i<phase;i++)n12_lcd_schedule(&schedule,&base,1,data);
  memset(data,0xa5,8);
  assert(!n12_lcd_schedule(&schedule,&base,0,data));
  assert(!schedule.phase);
  for(unsigned j=0;j<8;j++)assert(data[j]==0xa5);
  assert(!n12_lcd_schedule(&schedule,&base,1,data));
  assert(n12_lcd_schedule(&schedule,&base,1,data)==0x290);
  assert(!n12_lcd_schedule(&schedule,0,1,data));
  assert(!schedule.phase);
  assert(!n12_lcd_schedule(&schedule,&base,1,0));
 }
 /* Verify every input pair, including ignored bits and byte wrap. */
 for(unsigned a=0;a<256;a++)for(unsigned b=0;b<256;b++){
  unsigned c=((a%4)*64+b/4+40)%256;
  assert(n12_ambient_renderer_arg(a,b)==(uint8_t)(2*(int)c-200));
 }
 const uint8_t glyphs[]={63,24,118,124,89,109,111,56,127,125};
 for(unsigned raw=0;raw<256;raw++){
  uint8_t g[3]={0xa5,0xa5,0xa5};
  int valid=raw>=1&&raw<=99;
  assert(n12_temperature_digits(raw,g)==valid);
  if(valid){
   unsigned whole=raw/2;
   assert(g[0]==glyphs[whole/10]);
   assert(g[1]==glyphs[whole%10]);
   assert(g[2]==glyphs[raw%2?5:0]);
  }else assert(g[0]==0xa5&&g[1]==0xa5&&g[2]==0xa5);
 }
 assert(!n12_temperature_digits(44,0));
 /* Independent per-byte oracle for the four stock selector routines.
  * Sweep every selector and every uniform initial byte value.
  */
 for(unsigned slot=0;slot<4;slot++)for(unsigned selector=0;selector<256;selector++)for(unsigned fill=0;fill<256;fill++){
  uint8_t seg[14],ind[14],es[14],ei[14];
  memset(seg,fill,14);memset(ind,255-fill,14);
  memcpy(es,seg,14);memcpy(ei,ind,14);
  unsigned g=selector<10?glyphs[selector]:selector==10?64:0;
  if(slot<2){
   const unsigned source[]={5,0,4,6,1,3,2};
   unsigned mask=slot==0?16:8;
   for(unsigned j=0;j<7;j++)es[j]=(uint8_t)((es[j]&~mask)|((g&(1u<<source[j]))?mask:0));
  }else{
   unsigned digit=(g&1)|((g&32)>>4)|((g&16)>>2)|((g&64)>>3);
   if(slot==2){
    ei[0]=(uint8_t)((ei[0]&~24u)|((g&4)<<2)|(g&8));
    ei[2]=(uint8_t)((ei[2]&~15u)|digit);
    ei[3]=(uint8_t)((ei[3]&~8u)|((g&2)<<2));
   }else{
    ei[0]=(uint8_t)((ei[0]&~3u)|((g&4)>>1)|((g&8)>>3));
    ei[1]=(uint8_t)((ei[1]&~15u)|digit);
    ei[2]=(uint8_t)((ei[2]&~16u)|((g&2)<<3));
   }
  }
  assert(n12_display_digit(seg,ind,(N12Digit)slot,selector));
  assert(!memcmp(seg,es,14)&&!memcmp(ind,ei,14));
 }
 uint8_t seg[14]={0},ind[14]={0},blank[14]={0};
 assert(!n12_display_digit(seg,ind,(N12Digit)4,8));
 assert(!n12_display_digit(seg,ind,(N12Digit)-1,8));
 assert(!n12_display_digit(0,ind,N12_DIGIT_16B8,8));
 assert(!n12_display_digit(seg,0,N12_DIGIT_1C00,8));
 assert(!memcmp(seg,blank,14)&&!memcmp(ind,blank,14));
 /* Both digits in each buffer must coexist. */
 assert(n12_display_digit(seg,ind,N12_DIGIT_16B8,8));
 assert(n12_display_digit(seg,ind,N12_DIGIT_176C,8));
 assert(n12_display_digit(seg,ind,N12_DIGIT_1C00,8));
 assert(n12_display_digit(seg,ind,N12_DIGIT_1C7C,8));
 for(unsigned j=0;j<7;j++)assert(seg[j]==24);
 assert(ind[0]==27&&ind[1]==15&&ind[2]==31&&ind[3]==8);
 puts("262144 digit placement combinations passed");
 /* 1570 oracle: per-glyph bit positions from BFI instructions.
  * Full byte argument domain including the three sentinel branches.
  */
 const uint8_t allglyph[]={63,24,118,124,89,109,111,56,127,125,7,78,91,24,0,4};
 const unsigned dest[]={1,4,6,5,2,0,3};
 const unsigned shift[]={0,2,1};
 for(unsigned raw=0;raw<256;raw++)for(unsigned fill=0;fill<256;fill++){
  uint8_t a[14],b[14],ea[14],eb[14];
  memset(a,fill,14);memset(b,255-fill,14);
  memcpy(ea,a,14);memcpy(eb,b,14);
  unsigned sel[3];
  if(raw==0){sel[0]=14;sel[1]=10;sel[2]=11;}
  else if(raw==254){sel[0]=14;sel[1]=14;sel[2]=14;}
  else if(raw==255){sel[0]=14;sel[1]=12;sel[2]=13;}
  else{sel[0]=raw/20;sel[1]=(raw/2)%10;sel[2]=(5*(raw%10))%10;}
  int normal=raw!=0&&raw!=254&&raw!=255;
  eb[6]&=(uint8_t)~24u;eb[13]&=(uint8_t)~2u;
  if(normal){eb[6]|=16;eb[13]|=2;}
  for(unsigned digit=0;digit<3;digit++)for(unsigned bitno=0;bitno<7;bitno++){
   unsigned mask=1u<<shift[digit];
   if(allglyph[sel[digit]]&(1u<<bitno))ea[dest[bitno]]|=mask;
   else ea[dest[bitno]]&=(uint8_t)~mask;
  }
  assert(n12_temperature_render(a,b,raw));
  assert(!memcmp(a,ea,14)&&!memcmp(b,eb,14));
 }
 memset(seg,0,14);memset(ind,0,14);
 assert(!n12_temperature_render(0,ind,44));
 assert(!n12_temperature_render(seg,0,44));
 assert(!memcmp(seg,blank,14)&&!memcmp(ind,blank,14));
 /* Renderer and earlier digit slots occupy disjoint bits. */
 assert(n12_display_digit(seg,ind,N12_DIGIT_16B8,8));
 assert(n12_display_digit(seg,ind,N12_DIGIT_176C,8));
 assert(n12_temperature_render(seg,ind,45));
 for(unsigned j=0;j<7;j++)assert((seg[j]&24u)==24);
 assert(n12_temperature_render(seg,ind,254));
 for(unsigned j=0;j<7;j++)assert(seg[j]==24);
 assert(!ind[6]&&!ind[13]);
 puts("65536 raw temperature renderer combinations passed");
 /* Exhaustive setpoint source, including off-state sentinel. */
 const uint8_t modes[]={0,8,0x78,0x80,0xff};
 for(unsigned a=0;a<256;a++)for(unsigned b=0;b<256;b++)for(unsigned m=0;m<sizeof modes;m++){
  uint8_t c[4]={0,a,b,modes[m]};
  unsigned expected=(c[3]&120)?(2*(10*(a/16)+a%16)+(b/8%8!=0))%256:254;
  assert(n12_setpoint_renderer_arg(c)==expected);
 }
 N12LcdFrames template;
 memset(&template,0xa5,sizeof template);
 uint8_t climate[4]={0,0x23,8,8},ambient[8]={0};
 N12LcdFrames f=template,expect=template;
 n12_temperature_render(expect.segments,expect.indicators,47);
 expect.indicators[6]&=(uint8_t)~2u;
 assert(n12_lcd_climate(&f,climate,4,0,0));
 assert(!memcmp(&f,&expect,sizeof f));
 climate[3]=0;f=template;expect=template;
 n12_temperature_render(expect.segments,expect.indicators,254);
 expect.indicators[6]&=(uint8_t)~2u;
 assert(n12_lcd_climate(&f,climate,4,0,0));
 assert(!memcmp(&f,&expect,sizeof f));
 climate[0]=2;
 for(unsigned a=0;a<256;a++)for(unsigned b=0;b<256;b++){
  ambient[5]=a;ambient[6]=b;
  unsigned c=(64*(a%4)+b/4+40)%256;
  int valid=c>=101&&c<=149;
  f=template;expect=template;
  if(valid){
   n12_temperature_render(expect.segments,expect.indicators,(uint8_t)(2*(c-100)));
   expect.indicators[6]|=2;
  }
  assert(n12_lcd_climate(&f,climate,4,ambient,8)==valid);
  assert(!memcmp(&f,&expect,sizeof f));
 }
 f=template;
 assert(!n12_lcd_climate(&f,climate,3,ambient,8));
 assert(!n12_lcd_climate(&f,climate,5,ambient,8));
 assert(!n12_lcd_climate(&f,climate,4,ambient,7));
 assert(!n12_lcd_climate(&f,climate,4,0,0));
 assert(!n12_lcd_climate(&f,0,0,ambient,8));
 assert(!n12_lcd_climate(0,climate,4,ambient,8));
 assert(!memcmp(&f,&template,sizeof f));
 puts("327680 setpoint and 65536 ambient overlay combinations passed");
 /* Exhaustive A[1] transition: previous byte, flag byte, eight airflow codes. */
 const uint8_t codes[]={0,8,16,24,64,72,80,88};
 const uint8_t airflow[]={0,16,8,24,64,80,0,0};
 for(unsigned prev=0;prev<256;prev++)for(unsigned flags=0;flags<256;flags++)for(unsigned m=0;m<8;m++){
  uint8_t c[4]={flags,0,(uint8_t)(codes[m]>>4),(uint8_t)((codes[m]&8u)<<4)};
  unsigned expected=prev&0x7a;
  if(flags&64)expected|=128;
  if(flags&16)expected|=4;
  if(flags&4)expected|=1;
  if(m>0&&m<6)expected=(expected&0xa7)|airflow[m];
  assert(n12_climate_a1(prev,c)==expected);
 }
 /* Per-bit oracle from 1390..150c, including preserved bit 8.4 at fan=0. */
 for(unsigned a=0;a<256;a++)for(unsigned fan=0;fan<16;fan++)for(unsigned fill=0;fill<256;fill++){
  uint8_t actual[14],expected[14];
  memset(actual,fill,14);memset(expected,fill,14);
  const unsigned byte[]={9,9,9,9,8,8,13,11,8,6,7,7,7,7,12,12,12,13};
  const unsigned bit[]={1,2,3,4,0,2,3,1,3,2,4,0,2,3,0,1,2,2};
  const unsigned on[]={fan!=0,fan!=0,fan>=2,fan>=3,fan>=4,fan>=5,fan>=6,fan>=7,fan&&(a&1),fan&&(a&1),fan&&(a&4),1,(a&128)!=0,(a&128)==0,1,(a&64)!=0,(a&16)!=0,(a&8)!=0};
  for(unsigned j=0;j<sizeof byte/sizeof *byte;j++){
   unsigned mask=1u<<bit[j];
   if(on[j])expected[byte[j]]|=mask;else expected[byte[j]]&=(uint8_t)~mask;
  }
  if(fan){if(a&2)expected[8]|=16;else expected[8]&=(uint8_t)~16u;}
  n12_climate_indicators(actual,a,fan);
  assert(!memcmp(actual,expected,14));
 }
 uint8_t state=0x22,cl[4]={0x54,0x23,1,64};
 f=template;expect=template;
 n12_climate_indicators(expect.indicators,0xaf,7);
 assert(n12_lcd_climate_status(&f,cl,4,&state));
 assert(state==0xaf&&!memcmp(&f,&expect,sizeof f));
 assert(!n12_lcd_climate_status(&f,cl,3,&state));
 assert(!n12_lcd_climate_status(&f,cl,4,0));
 assert(!n12_lcd_climate_status(&f,0,4,&state));
 assert(!n12_lcd_climate_status(0,cl,4,&state));
 assert(state==0xaf&&!memcmp(&f,&expect,sizeof f));
 /* Status and temperature own disjoint bits. */
 N12LcdFrames first=template,second=template;
 uint8_t pa=0x22,pb=0x22;
 assert(n12_lcd_climate_status(&first,cl,4,&pa));
 assert(n12_lcd_climate(&first,cl,4,0,0));
 assert(n12_lcd_climate(&second,cl,4,0,0));
 assert(n12_lcd_climate_status(&second,cl,4,&pb));
 assert(pa==pb&&!memcmp(&first,&second,sizeof first));
 puts("524288 A1 transitions and 1048576 HVAC indicator patterns passed");
 puts("LCD, 65536 control and 262144 status combinations passed");
}
