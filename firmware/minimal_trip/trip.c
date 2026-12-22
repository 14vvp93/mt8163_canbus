/* MTF protocol core. No hardware access. Experimental, not flashable. */
#include <stdint.h>
#include <stdbool.h>

typedef struct { uint16_t id; uint8_t len; uint8_t data[8]; } mtf_frame;
typedef enum { MTF_IDLE, MTF_MENU, MTF_INFO, MTF_CLOCK } mtf_mode;

/* Exact observed SimpleSoft capture 2 payloads; not proof of INFO success. */
bool mtf_frame28f(mtf_mode mode, mtf_frame *out)
{
    if (!out || (unsigned)mode > MTF_CLOCK) return false;
    static const uint8_t d4[] = {0xA0, 0x20, 0x28, 0x30};
    static const uint8_t d7[] = {0, 0, 0x10, 0x08};
    *out = (mtf_frame){0x28F, 8, {0x80,0,0,0,d4[mode],0,0,d7[mode]}};
    return true;
}

#ifdef MTF_TEST
#include <assert.h>
#include <string.h>
int main(void)
{
    mtf_frame f;
    const uint8_t expected[][8] = {
        {0x80,0,0,0,0xA0,0,0,0},
        {0x80,0,0,0,0x20,0,0,0},
        {0x80,0,0,0,0x28,0,0,0x10},
        {0x80,0,0,0,0x30,0,0,0x08}
    };
    for (int i=0;i<4;i++) {
        assert(mtf_frame28f((mtf_mode)i,&f));
        assert(f.id==0x28F && f.len==8);
        assert(memcmp(f.data,expected[i],8)==0);
    }
    assert(!mtf_frame28f((mtf_mode)4,&f));
    assert(!mtf_frame28f(MTF_IDLE,0));
    return 0;
}
#endif
