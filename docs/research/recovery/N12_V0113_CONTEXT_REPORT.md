# V0113 development package 2: shared context, timer and UART candidate

Baseline 55c09ad, offline CI [50621048476](https://github.com/14vvp93/mt8163_canbus/actions/runs/50621048476) passed. No changes to V0112 backup or stock image.

## Timer and ownership

The original [scheduler audit](../protocol/RAISE_SCHEDULER_AND_QUEUE_AUDIT.md) and [clock calculation](../hardware/RAISE_CLOCK_CAN_TIMING_VERIFIED.md) establish nominal TIM4 1 ms updates, divided flags that coalesce, no verified free-running stock 32-bit time counter. The SHA-bound Actions audit checks vector 46, handler 08007048, pending-test BL, conditional skip and verified pending-event clear BL at 0800705C -> 08007138 (file offsets 48DC -> 49B8). It prints exact source bytes and literal references. Do not count unchecked IRQ entries or coalesced foreground flags. The new timer bridge preserves r0/r1, flags, original LR and eight-byte stack alignment, increments one aligned IRQ-owned volatile 32-bit tick, then tail-calls the original clear routine. This is an uninstalled candidate. IRQ masking can coalesce events; no wall-time accuracy implied.

The actual context provider now lives in v0113_state.c and shares one N12FirstUpdate with the CAN bridge and reporting. Explicit start/stop clears evidence, report state and previous validity. A backward/half-range-discontinuous clock disables the context; natural wrap is valid. Service even without RX. External qualified startup and foreground owner must initialize BSS before hook activation, and call stop when clock/link/capture qualification is lost. No MMIO, hardware wiring, absolute RAM assignment, stock firmware mutation or timing measurement.

## UART

Reuse the existing BK v1 17-byte FC sample encoding and 9-slot priority cursor. No duplicate CAN cache. At most one frame per 200 counter ticks (nominal 5 Hz, 85 bytes/s total); speed slot alternates with other ready slots. The transmit queue must be empty, host must have explicitly negotiated safe coexistence, and synchronous queue callback must accept before advancing cursor/sequence. A failed enqueue or busy stock queue does not commit. Expired data produces a zero-valued stale-marked sample; expiry pending through congestion. Command remains caller-supplied and test-only, no on-wire allocation or physical send. Host session must clear validity across disconnect; 43E independent body evidence remains in observer but is not yet serialized by BK v1. No calibration or individual door/trunk identification implied.

## Memory and build

The upper-SRAM and higher-Flash literal scan is read-only; the known N32G432CB device-pack limits and actual V0112 Flash read do not prove physical SRAM allocation, unseen computed references, stack headroom or IAP compatibility. No fixed available address approved. CI compiles timer bridge and context, validates both tail relocations, combines components as an ELF REL object (no absolute address, startup, executable, UPG or patch), checks context/tick symbols resolved and original dispatcher/clear unresolved, and reports resource/stack/relocations. Remaining deployment gates: initialized RAM/Flash placement, stack/IRQ/timing/loss qualification, UART ownership/negotiation and independent restoration. No hardware writes. No Android work.

Next: choose qualified initialization and foreground service/queue hookup for this combined object; keep stock behavior unchanged and preserve V0112 restoration.
