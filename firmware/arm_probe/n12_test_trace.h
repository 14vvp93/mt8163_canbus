#ifndef N12_TEST_TRACE_H
#define N12_TEST_TRACE_H
/* Test-only byte trace. Do not compare struct padding or inactive outputs. */
#include <assert.h>
#include <stdio.h>
static FILE *trace_file;
static inline void trace_open(int argc,char **argv){
 assert(argc<=2);
 if(argc==2){trace_file=fopen(argv[1],"wb");assert(trace_file);}
}
static inline void trace_byte(unsigned b){
 if(trace_file)assert(fputc((int)(b&255u),trace_file)!=EOF);
}
static inline void trace_lcd(unsigned mask,const N12LcdOutput *o){
 trace_byte(mask);
 if(mask&N12_LCD_EMIT_CAN){
  trace_byte(o->can_id);trace_byte(o->can_id>>8);
  for(unsigned i=0;i<8;i++)trace_byte(o->can_data[i]);
 }
 if(mask&N12_LCD_EMIT_SPI){
  trace_byte(o->spi.length);
  for(unsigned i=0;i<o->spi.length;i++)trace_byte(o->spi.wire[i]);
 }
 if(mask)trace_byte(o->layers);
}
static inline void trace_close(void){
 if(trace_file)assert(!fclose(trace_file));
}
#endif
