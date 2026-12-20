# V0113 stock-preserving firmware integration, package 1

User decision (2026-12-20): begin firmware development on the V0113 application. Work and validation exclusively in GitHub and GitHub Actions. The verified owner V0112 backup remains the independent recovery reference; do not replace or publish it.

## Fixed baseline

- V0113 full backup: SHA-256 7bcba9bae9c3d0adfd806d4c6a104c510f9179e56b891ad8d7e08fcd4e92bc0a (pinned third-party stock backup).
- V0113 application: SHA-256 3d6d2f68e81bf8030ec029109cd9898067788e464104fdc34c8c4ca9ca8b0101, 21788 bytes at 08002800..08007D1C (exclusive).
- IAP-RZ-00-0002-N12 loader: identical in owner V0112 and reference V0113; no changes planned.
- Existing CI baseline: 56242b5, [run 50618659454](https://github.com/14vvp93/mt8163_canbus/actions/runs/50618659454), passed.

Retain V0113 stock CAN, UART, ADC steering, display, climate, and output behavior. Add passive telemetry first; replace only specifically validated functions in later packages. Do not activate speculative alternative decoders. See N12_OWNER_V0112_BACKUP.md and N12_OBSERVER_SITE_AUDIT.md for source anchors.

## First real integration source

`firmware/arm_probe/v0113_bridge.S` defines a Cortex-M4 Thumb relocatable replacement-call entry. Original foreground consumer BL at 08002D26 calls stock dispatcher 08002CAC with a pointer to a 20-byte record (return 08002D2A). The bridge saves r0-r3, r12 and original LR on an eight-byte-aligned stack (24 bytes additional before the observer call), calls the existing bounded passive module through a C adapter, restores the registers, and tail-branches to the original dispatcher symbol. The stock dispatcher returns directly to the original consumer; its input is not changed, including rejected records. Under AAPCS the observer preserves callee-saved registers; the stock dispatcher does not depend on incoming flags. No hook installed.

`v0113_bridge.c` passes exactly the original record and the qualified consumer timestamp to first_update.c. External context provider must return NULL until initialized and qualified (including loss/clock validity), reset state at activation/loss, and supply a monotonic timestamp in the single foreground ownership domain. No guessed clock/register or RAM addresses; NULL context bypasses only our observer, never stock dispatch.

The build emits separate ARM REL objects; the bridge's original dispatcher and context provider remain unresolved symbols. No link placement, patched firmware, installation package, UART allocation, flash or vehicle writes. Preserve split source freshness and reject malformed/unsupported observations, but preserve stock callback behavior. Host regression covers available/unavailable context, record preservation, malformed frames and session loss. CI checks the Thumb call and tail branch relocations in the ARM object; hardware execution, additional nested stack and latency are not yet qualified.

## Next package

Qualify concrete context/time source and memory placement against the exact V0113 baseline; keep the verified backup/restore gate independent. Then bounded stock-compatible UART reporting and required Mazda functions (speed, doors/trunk, exterior temperature, climate, lighting and steering/INFO). Confirm physical interpretations before exposing engineering units or changing stock outputs. Android remains deferred.
