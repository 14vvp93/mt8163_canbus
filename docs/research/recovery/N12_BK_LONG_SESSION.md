# Long-session freshness and timer audit

Baseline `782fa11`: offline [#147](https://github.com/14vvp93/mt8163_canbus/actions/runs/49703862122), public replay [#28](https://github.com/14vvp93/mt8163_canbus/actions/runs/49703862174) passed. Cortex-M4 object report: BSS 1408 B, scheduler text 12002 B, scheduler step static frame 88 B, lifecycle event static frame 160 B. These are object measurements, not complete deployed resource usage.

## Candidate defect and correction

A timestamp subtraction alone cannot distinguish a new receipt from a receipt one full timer range old. The foreground service already requires time progress of no more than half the unsigned range between calls. Under that contract:
- Permanently clear BK freshness bits after half-range age, the maximum supported per-source read limit. Keep raw receipt bytes and raw receipt mask for historical evidence; one new sample restores only its slot. Reject greater-than-half-range limits consistently in the common freshness helper.
- Expire climate and ambient history during service even if candidate LCD output is deferred; preserve the existing 2000-tick policy.
- Expire the local clock pair after its existing 60000-tick render window. Clear the CAN order cursor after 2000 ticks (no still-admissible input can precede it); new traffic after prolonged silence is not rejected on an ambiguous timestamp comparison.
- Clear expired key evidence at half-range even if optional silence policy is disabled. A held gesture beyond half-range is canceled and requires a neutral sample before a new gesture. Keep INFO deadline fault evaluation ahead of gesture cancellation.
- No new state fields, physical unit assumptions, gate cadence, command dispatch or hardware operations. Stock sticky 401/433 presence semantics are unchanged. External callers of isolated read-only observers must still maintain their own continuity/expiry; a complete unobserved timer wrap cannot be inferred from a 32-bit timestamp. Drain timeout remains a diagnostic, not a persistent real-time measurement.

## Validation

Scheduler endurance now covers one additional session advancing through a full modulo-32-bit timer range in steps no greater than half range, from all nine accepted CAN slots, clock pair, key evidence and held gesture. Checks include 2000/2001, 60000/60001, half/half+1, wrap, new reception, and preservation of RUN. BK integration checks all 512 mixed expired/fresh masks, invalid limits and one-slot reactivation; gesture tests all six held code paths through full wrap and neutral rearm.

13 local C regression executables passed with GCC C11/O2/Wall/Wextra/Werror (lifecycle, scheduler, endurance, recovery, scheduler INFO/local, gesture, BK integrated/raw signals, gesture edges/exclusive, INFO deadline, single snapshot). The existing integrated test now reports 670767 checks and 100-byte host BkState. Full CI and new ARM resource report pending. No measured device cadence, no physical verification or deployment.
