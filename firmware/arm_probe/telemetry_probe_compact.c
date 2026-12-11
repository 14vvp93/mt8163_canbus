#include <stdint.h>
#include <stddef.h>

/* Offline prototype. Single-threaded observer, no device I/O. */
typedef struct {
    uint8_t data[45];
    uint8_t valid;
} CompactProbe;

_Static_assert(sizeof(CompactProbe) == 46, "unexpected layout");

void compact_reset(CompactProbe *p) {
    for (unsigned i = 0; i < sizeof *p; ++i)
        ((uint8_t *)p)[i] = 0;
}

int compact_observe(CompactProbe *p, const uint8_t *r, size_t n) {
    if (n != 20 || r[8] || r[9] || r[2] || r[3]) return 0;
    unsigned id = r[0] | ((unsigned)r[1] << 8);
    unsigned offset, dlc, bit;
    switch (id) {
        case 0x201: offset=0;  dlc=8; bit=0; break;
        case 0x420: offset=8;  dlc=8; bit=1; break;
        case 0x265: offset=16; dlc=2; bit=2; break;
        case 0x433: offset=18; dlc=8; bit=3; break;
        case 0x285: offset=26; dlc=3; bit=4; break;
        case 0x400: offset=29; dlc=8; bit=5; break;
        case 0x460: offset=37; dlc=8; bit=6; break;
        default: return 0;
    }
    if (r[10] != dlc) return 0;
    for (unsigned i=0; i<dlc; ++i) p->data[offset+i]=r[11+i];
    p->valid |= (uint8_t)(1u << bit);
    return 1;
}
