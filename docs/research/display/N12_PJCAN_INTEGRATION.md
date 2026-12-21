# PJCAN-derived V0113 INFO edge trial and passive fields

2026-12-21. User approved implementing PJCAN findings after the V0113 #107 test (MODE entry/exit and timeout work; no native page advance). Evidence: [archived INFO disassembly](../../../research/pjcan/README.md), [capability and signal report](../../../research/pjcan/CAPABILITIES.md), [field result](N12_TRIPCOMPUTER_FIELD_RESULT.md).

- Isolated functional-trial change: in local TripComputer mode, seed D4 bit7 from the existing stock record, retain its accepted state and XOR bit7 for the first accepted press and release enqueue. Retain bit5 and INFO bit3 behavior, preserve other bits and bytes (including D7); repeated high/low frames and rejected enqueues do not toggle again. For an idle seed of 20, candidate sequence 20/A8/20; for A0, A0/28/A0. Stock-high INFO conflict is passed through and not counted. Exit, timeout and gate loss restore stock. Do not infer queue acceptance proves bus acknowledgement. Timing (200 ms/1500 ms, 200 ms gap), 401 gate, key mapping, text, media routing and stock templates stay unchanged. No speculative 401 injection or change of cadence.
- Direct unit tests cover both bit7 seeds, retry failures, repeat, release, unrelated D4 bits and stock-high conflict. Real target bridge tests expect new high state, preserve text, stock gate, media and timeout. Full offline, public capture and integration audit CI required.
- Passive C typed accessor `n12_first_read_pjcan` for already-observed 420/265/433/285/460: signed coolant and FF validity, indicator enum, ACC nonzero, raw 433 five-bit slice and two raw temperature/control channels, raw restraint bits. No changes to persistent state, stock ABI, CAN RX IDs, DLC, UART B1 report schema or device I/O. This is a source-backed read view; actual target already forwards these same raw bytes, so no duplicate MCU calculations in foreground. App decodes on receipt.
- Diagnostic app retains existing dashboard and known formulas, fixes misleading restraint bit0 to B1 bits5/6 (polarity unknown), exposes raw temperature magnitude/control pairs, adds separately marked ACC candidate, shows unavailable for 0xFF or wrap-range coolant, and rejects invalid slot lengths. Existing doors/ambient/motion labels and source assumptions otherwise unchanged. 2A0 and 3BA climate mappings, 38A and fuel calibration remain research; our BK 2A0 DLC4 does not support PJCAN B4 read. No new transmit requests.
- Automatic builds validate active linked candidate and codec, but only publish integration audit, not flashable UPG. The existing bench export is gated on explicit manual recovery verification/approval, because owner backup is not yet an independently demonstrated restore. This is not a release/deployment.
- Car validation still needed; parked passive 28F trace and actual page response remain decisive. Do not change several INFO variables at once.

## Validation result

Source commit [2e28888](https://github.com/14vvp93/mt8163_canbus/commit/2e28888d19ceb4c965ad46bda3b8579de72a4592). All four checks passed:
- [Offline regression](https://github.com/14vvp93/mt8163_canbus/actions/runs/50873949390), including new C tests.
- [V0113 integration](https://github.com/14vvp93/mt8163_canbus/actions/runs/50873949392), [audit artifact](https://github.com/14vvp93/mt8163_canbus/actions/runs/50873949392/artifacts/17469827469). Verified active link, image diff, container checks; bench upload skipped per recovery gate.
- [Public BK replay](https://github.com/14vvp93/mt8163_canbus/actions/runs/50873949350).
- [Android APK and protocol/decoder regression](https://github.com/14vvp93/mt8163_canbus/actions/runs/50873949386), [APK artifact](https://github.com/14vvp93/mt8163_canbus/actions/runs/50873949386/artifacts/17468742739).

Software validation only; no vehicle or flash readback. New APK consumes existing B1 wire schema and can be used with previous firmware. New INFO trial has not been installed or vehicle-tested.

## Owner-requested individual bench export

The owner explicitly requested the UPG after being informed that recovery had not been independently qualified. Export only this source-tested bench candidate; do not mark physical recovery or production deployment approved. The one-off workflow condition pins the parent commit and exact request commit message. A normal push stays audit-only. The package includes an updater copied from the current repository and restricted to the exact generated UPG length plus the two previously supported lengths, along with the matching SHA-256 manifest, package info and deployment-blocked status. No changes to firmware logic in the export batch; no hardware operation.
