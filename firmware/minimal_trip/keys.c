/* Selector 4 bins recovered from V0113. No UART or head-unit dependency. */
#include <stdint.h>
#include <stdbool.h>
typedef struct {
 uint8_t stable,candidate;
 uint32_t since;
} mtf_keys;
typedef struct { uint8_t raw,marker; uint32_t time; } mtf_key_event;
uint8_t mtf_adc_key(uint16_t v)
{
 if(v>=3087 || v<112) return 0;
 if(v>=2464) return 0x16;
 if(v>=1823) return 0x11;
 if(v>=1219) return 0x12;
 if(v>=752) return 0x13;
 if(v>=380) return 0x14;
 return 0x15;
}
/* At most two events: release old key, then press new key.
 * Caller samples every 10 ms and retains events until service accepts them. */
unsigned mtf_keys_sample(mtf_keys *s,uint16_t adc,uint32_t now,mtf_key_event out[2])
{
 uint8_t k=mtf_adc_key(adc);
 if(k!=s->candidate) { s->candidate=k; s->since=now; return 0; }
 if(k==s->stable || (uint32_t)(now-s->since)<50u) return 0;
 unsigned n=0;
 if(s->stable) out[n++]=(mtf_key_event){s->stable,0,now};
 if(k) out[n++]=(mtf_key_event){k,1,now};
 s->stable=k;
 return n;
}
#ifdef MTF_KEYS_TEST
#include <assert.h>
int main(void)
{
 const uint16_t edges[]={0,111,112,379,380,751,752,1218,1219,1822,1823,2463,2464,3086,3087,4095};
 const uint8_t raw[]={0,0,0x15,0x15,0x14,0x14,0x13,0x13,0x12,0x12,0x11,0x11,0x16,0x16,0,0};
 for(unsigned i=0;i<sizeof raw;i++) assert(mtf_adc_key(edges[i])==raw[i]);
 mtf_keys s={0}; mtf_key_event e[2];
 assert(!mtf_keys_sample(&s,2752,0,e));
 assert(!mtf_keys_sample(&s,2752,49,e));
 assert(mtf_keys_sample(&s,2752,50,e)==1 && e[0].raw==0x16 && e[0].marker==1);
 assert(!mtf_keys_sample(&s,2176,60,e));
 assert(mtf_keys_sample(&s,2176,110,e)==2 && e[0].marker==0 && e[1].raw==0x11);
 assert(!mtf_keys_sample(&s,3422,120,e));
 assert(mtf_keys_sample(&s,3422,170,e)==1 && e[0].marker==0);
 return 0;
}
#endif
