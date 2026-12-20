#ifndef N12_V0113_BRIDGE_H
#define N12_V0113_BRIDGE_H
#include "first_update.h"

/* Integration-owned single foreground context. Return NULL unless state and
 * clock are qualified. Reset state at activation/loss. Service/read/reset
 * must share the same owner; no IRQ or concurrent access. */
N12FirstUpdate *n12_v0113_context(uint32_t *now);
void n12_v0113_observe_record(const uint8_t *record);

/* ARM REL entry. Stock dispatcher receives the original immutable record.
 * Actual hook address, symbol bindings and stack qualification are deferred. */
void n12_v0113_bridge(const uint8_t *record);
#endif
