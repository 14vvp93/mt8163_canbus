# Raise RZ-MZD05 first-update object (non-flashable)

User explicitly selected the existing Raise RZ-MZD05 adapter, not ESP32 firmware. Baseline d5ffba9; offline CI 50330040642 passed. Strategy: preserve the installed stock transport, LCD, steering, climate, power and reverse output behavior. First custom addition is passive telemetry; do not replace the entire runtime or enable experimental routes.

## Implemented payload source

firmware/arm_probe/first_update.c/.h defines versioned ABI 1 for a relocatable foreground observer. Uses existing tested BK compact decoder, per-source age/freshness and independent 433/43E body evidence, with an explicit reset, half-range clock/service contract and discontinuity handling. Accepts the known 20-byte stock RX record shape; exact DLC for nine slots, 43E DLC6..8, rejects extended/RTR, malformed and unsupported records. Does not mutate the original record or interrupt the stock dispatch. It has no hardware accesses, global allocation, fixed placement, startup/vector table, new UART messages or TX path. The eventual caller must initialize caller-owned memory, supply monotonic consumer ticks, call reset on session/loss boundaries, and continue original dispatch irrespective of observer result. Snapshot validity only describes freshness of candidate source records; no physical calibration, individual door/trunk identity, fuel scale or electrical outputs are asserted.

Exports: n12_first_abi, n12_first_reset, n12_first_service, n12_first_observe, n12_first_read. A failed read is not valid; consumer must check return status and source masks. Stock-origin fields, candidate formulas and raw evidence remain separate. No Android APK changes. Stock-preserving integration and reporting route remain deliberately unlinked; the target ABI wrapper will need to be redesigned for the additional clock argument once an actual location and time source are qualified.

## Build and validation

Host regression compiles both C translation units with GCC C11 -Wall -Wextra -Werror and UBSan. Passed 131072 record boundary cases; 12 allowed ID/DLC combinations; exact input preservation, independent 433/43E state, freshness, timer wrap, reset, malformed input and invalid TTL checks. Host sizes: 120-byte caller-owned state, 74-byte snapshot; actual ARM code/stack/ABI reports produced separately by CI.

scripts/build_first_update_object.sh compiles the object with Clang Cortex-M4 Thumb freestanding C11. It checks ELF type REL and Machine ARM, records size, sections, symbols, relocations, static function stack frames and SHA256. The CI artifact is explicitly NON-FLASHABLE. No linker script, absolute addresses, binary conversion, executable image, installation UPG or flashing commands are generated. An object size does not prove free space or nested stack safety.

## Remaining deployment gates (actual adapter)

1. Identify actual MCU and logic levels, verify physical SWD/service access without erasing or changing protections. User has ESP32-S3 and no programmer; a qualified read-only debug probe could be evaluated as an alternative, but no compatibility or wiring is assumed.
2. Establish two full independent readbacks and installed loader identity, plus independent restoration capability. Original archived UPG is app-only; pinned third-party IAP has interrupted-update and exhausted-retry failure paths (see N12_IAP_CONTROL_FLOW.md).
3. Establish qualified flash and RAM placement, stack and clock/IRQ contract. The previous observer audit found no safe insertion range and no qualified RAM allocation. No arbitrary address or binary gap may be chosen.
4. Integrate existing stock dispatch call and reporting route with stock preservation. Demonstrate exact stock replay behavior, target resource/latency review and compatible loader protocol before generating the installation artifact.
5. Separate pre-flash review and, only after recoverability established, a controlled bench validation. Do not initiate update to probe compatibility.

The original working Raise is not modified by this object. CI success proves source compiler/regression readiness, not readiness of a .upg or a release date. 
