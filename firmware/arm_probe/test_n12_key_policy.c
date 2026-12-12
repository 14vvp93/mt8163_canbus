#include "n12_key_policy.h"
#include <assert.h>
#include <stdio.h>
static void check(N12KeyChanges c,unsigned n,unsigned a,unsigned b){
 assert(c.count==n&&c.raw[0]==a&&c.raw[1]==b);
}
int main(void){
 N12KeyPolicy s;
 n12_key_policy_init(&s,7);
 check(n12_key_policy_set(&s,0,0x31),1,0x31,0);
 check(n12_key_policy_set(&s,2,0x31),0,0,0);
 check(n12_key_policy_set(&s,0,0),0,0,0);
 check(n12_key_policy_set(&s,2,0),1,0,0);
 check(n12_key_policy_set(&s,2,8),1,8,0);
 check(n12_key_policy_set(&s,1,0x12),0,0,0);
 check(n12_key_policy_set(&s,0,0x30),0,0,0);
 check(n12_key_policy_set(&s,2,0),2,0,0x30);
 check(n12_key_policy_set(&s,0,0),2,0,0x12);
 check(n12_key_policy_loss(&s),1,0,0);
 assert(!s.active&&!s.info&&!s.gate&&s.enabled==7);
 n12_key_policy_gate(&s,1);
 check(n12_key_policy_set(&s,1,0x11),0,0,0);
 assert(s.info);
 check(n12_key_policy_set(&s,0,0x30),1,0x30,0);
 check(n12_key_policy_set(&s,0,0),1,0,0);
 assert(s.info);
 n12_key_policy_gate(&s,0);assert(!s.info);
 n12_key_policy_gate(&s,1);
 check(n12_key_policy_set(&s,1,0x11),0,0,0);
 assert(!s.info);
 check(n12_key_policy_set(&s,1,0),0,0,0);
 check(n12_key_policy_set(&s,1,0x11),0,0,0);assert(s.info);
 check(n12_key_policy_set(&s,1,0x13),1,0x13,0);assert(!s.info);
 check(n12_key_policy_loss(&s),1,0,0);
 check(n12_key_policy_set(&s,1,0x11),1,0x11,0);
 n12_key_policy_gate(&s,1);assert(!s.info&&s.active==0x11);
 check(n12_key_policy_set(&s,1,0),1,0,0);
 check(n12_key_policy_loss(&s),0,0,0);
 for(unsigned mask=0;mask<8;mask++){
  for(unsigned source=0;source<3;source++){
   n12_key_policy_init(&s,(uint8_t)mask);
   unsigned raw=source==1?0x12:0x31;
   unsigned enabled=(mask>>source)&1;
   check(n12_key_policy_set(&s,source,(uint8_t)raw),enabled,enabled?raw:0,0);
   check(n12_key_policy_set(&s,source,(uint8_t)raw),0,0,0);
   check(n12_key_policy_set(&s,source,0xff),0,0,0);
   check(n12_key_policy_set(&s,99,0),0,0,0);
   check(n12_key_policy_set(&s,source,0),enabled,0,0);
  }
 }
 /* Exhaust all source levels in all input and release permutations. */
 static const uint8_t levels[3][4]={{0,8,0x30,0x31},{0,0x12,0x13,0x14},{0,8,0x30,0x31}};
 static const unsigned order[6][3]={{0,1,2},{0,2,1},{1,0,2},{1,2,0},{2,0,1},{2,1,0}};
 unsigned scenarios=0;
 for(unsigned a=0;a<4;a++)for(unsigned b=0;b<4;b++)for(unsigned c=0;c<4;c++)
 for(unsigned p=0;p<6;p++)for(unsigned q=0;q<6;q++){
  uint8_t raw[3]={levels[0][a],levels[1][b],levels[2][c]};
  uint8_t delivered=0;
  n12_key_policy_init(&s,7);
  for(unsigned t=0;t<6;t++){
   unsigned i=t<3?order[p][t]:order[q][t-3];
   N12KeyChanges o=n12_key_policy_set(&s,i,t<3?raw[i]:0);
   assert(o.count<=2);
   for(unsigned j=0;j<o.count;j++){
    assert(o.raw[j]!=delivered);
    assert(!delivered||!o.raw[j]);delivered=o.raw[j];
   }
   assert(delivered==s.active);
   assert(!delivered||delivered==s.held[0]||delivered==s.held[1]||delivered==s.held[2]);
   assert(delivered||!(s.held[0]||s.held[1]||s.held[2]));
  }
  assert(!s.active&&!delivered);scenarios++;
 }
 printf("Key policy: %u overlap scenarios passed\n",scenarios);
}
