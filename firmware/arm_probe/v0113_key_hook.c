#include <stdint.h>
#include <stddef.h>
/* Trial only: foreground owner, ADC dispatch quiescent during changes. */
#define STOCK 0x08006f35u
int n12_key_hook_update(volatile uint32_t *const slots[3],uint32_t hook,int enable){
 if(!slots || !(hook&1u) || hook==STOCK)return 0;
 const uint32_t expected=enable?STOCK:hook;
 const uint32_t replacement=enable?hook:STOCK;
 for(unsigned i=0;i<3;i++)
  if(!slots[i] || *slots[i]!=expected)return 0;
 for(unsigned i=0;i<3;i++)*slots[i]=replacement;
 return 1;
}
#ifdef N12_KEY_HOOK_TARGET
int n12_key_hook_target(uint32_t hook,int enable){
 volatile uint32_t *const slots[3]={
  (volatile uint32_t *)0x2000020cu,
  (volatile uint32_t *)0x20000218u,
  (volatile uint32_t *)0x20000224u
 };
 return n12_key_hook_update(slots,hook,enable);
}
#endif
