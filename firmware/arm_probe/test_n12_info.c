#include "n12_info.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 for(unsigned v=0;v<256;v++){
  N12Info p={0};
  assert(n12_info_start(&p,UINT32_MAX-99,0,1));
  assert(n12_info_byte(&p,v,99,1)==(v|8u));
  assert(!n12_info_start(&p,99,1,1));
  assert(n12_info_byte(&p,v,100,1)==(v&~8u));
  assert(n12_info_start(&p,200,1,1));
  assert(n12_info_byte(&p,v,1699,1)==(v|8u));
  assert(n12_info_byte(&p,v,1700,1)==(v&~8u));
  assert(n12_info_start(&p,1800,0,1));
  assert(n12_info_byte(&p,v,1801,0)==v);
  assert(n12_info_byte(&p,v,1802,1)==(v&~8u));
  assert(!n12_info_start(&p,1900,1,0));
 }
 puts("INFO: 2816 assertions passed");
}
