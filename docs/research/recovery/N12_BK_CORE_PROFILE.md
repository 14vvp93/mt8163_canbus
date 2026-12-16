# Core-only profile and bench admission checkpoint

Baseline `696fa14`: offline [#148](https://github.com/14vvp93/mt8163_canbus/actions/runs/49704344551) and public replay [#29](https://github.com/14vvp93/mt8163_canbus/actions/runs/49704344561) passed. Full Cortex-M4 objects: BSS 1408 B, scheduler text 12242 B, step static frame 88 B, lifecycle event static frame 160 B, recovery service static frame 32 B. Not a linked image or maximum stack.

## Consolidation

Two explicit compile profiles use the same stock lifecycle/scheduler source:
- Default (N12_CORE_ONLY=0): full research with integrated shadow/exclusive gesture, optional timed NEXT pulse and local numeric/clock route. These require existing explicit opt-ins.
- N12_CORE_ONLY=1: removes those integrated routes, associated optional members and direct configuration APIs from the compiled qualified key/recovery path. It retains stock ADC/CAN key arbitration and INFO levels, stock UART framing and parse-only RX, typed passive BK state, climate/LCD candidates including text, ordered bounded scheduling, loss, freshness, stop/rearm and backpressure guards. Existing independent host INFO/text helpers are retained as offline models, not automatic command dispatch.

Every translation unit sharing profile-dependent state must use the same flag; no binary ABI compatibility across profiles. This is an explicit stock-compatible research baseline, not a declaration of the final custom feature set or a flashable build. All experimental source/tests remain. The source-derived stock path and separate native UART/Android research remain distinct.

## Verification

Both profiles passed local qualified keys, recovery, lifecycle and scheduler tests, plus 256-session/512000-step endurance with all common invariants and complete timer wrap. The mixed replay produced 97634 matching UART bytes; test-only traces include publication batch boundaries, actual UART bytes, candidate masks, CAN ID/payload, SPI length/payload and active layers. Exact `cmp` verified 267033 identical trace bytes over 20000 synthetic frames. Full experimental local/INFO/gesture/deadline regression retained. Host sizeof N12Lifecycle 568 -> 504 B, N12QualifiedKeys 252 -> 188 B; host values only. ARM dual-profile size/static stack report and real public capture trace parity added to CI, pending results. Tests are not independent physical validation.

## Bench admission remains blocked

| Evidence | Status |
| --- | --- |
| Offline model, bounded queues and fault gates | Regression-tested; CI must pass for this revision |
| Exact MCU/revision, PCB net and voltage qualification | Unverified |
| Two independent matching full readbacks, original loader identity and independently established safe recovery route | Not available |
| Independent transmitter isolation, actual timing/electrical qualification | Unverified |
| Actual Mazda target capture (speed, trunk, ambient sign/scale, climate, SWC and LCD) | Incomplete; public replay cannot qualify target hardware |
| Physical operation authorization | Not granted |

See [bench readiness](N12_BENCH_READINESS.md), [recovery decision](N12_RECOVERY_DECISION.md) and [offline consolidation](N12_OFFLINE_CONSOLIDATION.md). No deployment image, hardware access, transmission, wiring or flashing performed. Avoid speculative new features until profile parity and hardware evidence are established.
