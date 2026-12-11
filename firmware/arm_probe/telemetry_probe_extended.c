#include <stdint.h>
#include <stddef.h>

/* Offline prototype: raw candidate samples, no device I/O. */
typedef struct {
    uint8_t data[8];
    uint8_t valid;
} Sample;
typedef struct {
    Sample frames[7]; /* 201, 420, 265, 433, 285, 400, 460 */
} Probe;

_Static_assert(sizeof(Probe) == 63, "unexpected state layout");

void probe_reset(Probe *p) {
    for (unsigned i = 0; i < 7; ++i) {
        p->frames[i].valid = 0;
        for (unsigned j = 0; j < 8; ++j) p->frames[i].data[j] = 0;
    }
}

int probe_observe(Probe *p, const uint8_t *r, size_t n) {
    if (n != 20 || r[8] || r[9] || r[2] || r[3]) return 0;
    unsigned id = r[0] | ((unsigned)r[1] << 8);
    unsigned slot, dlc;
    switch (id) {
        case 0x201: slot = 0; dlc = 8; break;
        case 0x420: slot = 1; dlc = 8; break;
        case 0x265: slot = 2; dlc = 2; break;
        case 0x433: slot = 3; dlc = 8; break;
        case 0x285: slot = 4; dlc = 3; break;
        case 0x400: slot = 5; dlc = 8; break;
        case 0x460: slot = 6; dlc = 8; break;
        default: return 0;
    }
    if (r[10] != dlc) return 0;
    for (unsigned i = 0; i < 8; ++i)
        p->frames[slot].data[i] = i < dlc ? r[11+i] : 0;
    p->frames[slot].valid = 1;
    return 1;
}

/* Candidate raw fields, not calibrated physical measurements. */
int probe_raw201(const Probe *p, uint16_t out[2]) {
    if (!p->frames[0].valid) return 0;
    const uint8_t *d = p->frames[0].data;
    out[0] = (uint16_t)(((unsigned)d[0] << 8) | d[1]);
    out[1] = (uint16_t)(((unsigned)d[4] << 8) | d[5]);
    return 1;
}
