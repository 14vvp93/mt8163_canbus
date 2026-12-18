# N12 recovery-first gate

Current priority: establish actual board compatibility and recovery before expanding target-specific firmware. Existing passive core remains research-only. No production changes.

## Evidence
- RAISE_ANDROID_UPDATER.md and RAISE_IAP_STATE_MACHINE.md: AutoCanUpgrade forwards original UPG bytes; adapter requests file offsets. Host selectors 06/07 query IAP/application versions; replies 86/87. No flash readback operation identified.
- Updater MT8163 candidate /dev/ttyMT1, configured car_serial_baud default 38400; runtime /dev/ttyS2 and 19200 are separate evidence, not interchangeable. Actual device routing must be observed.
- RAISE_HEADER_MASK_VERIFIED.md: header reconstruction exact for three original images; length and additive sum verified; tag unresolved. Loader acceptance not proven.
- Latest core CI: HAL #31 run 47898283886 and index #89 run 47898284442 successful.

## Read-only device checklist
1. Record CANBOX label, PCB revision, installed application version and updater package version.
2. With vehicle stationary, inspect updater UI for version-only display; do not press START or select an update if selection automatically starts transfer.
3. Read Android configuration via adb: pm path com.hcn.canupgrade; settings get system car_serial_baud. Neither command opens UART.
4. Prefer passive observation of stock version exchange. Do not open a second serial owner or send raw commands until routing, voltage and mode transitions are established.
5. If IAP version unavailable, do not infer loader absence: routing, baud and firmware mode remain alternatives.

## Deployment stop conditions
Version response alone does not prove write support or rollback. Original UPG contains application only, not complete flash backup. Require verified non-destructive backup/recovery route, exact target memory layout and compatible image before writing. No protection removal, erase, trial flash or guessed SWD wiring. If recovery unavailable, retain stock firmware and pursue independent Android decoder within stock data limits.

Budget: no purchase until device observations narrow the necessary equipment. Existing multimeter and power supply available.

## New pinned candidate-loader evidence

[N12 stock IAP reverse audit](N12_STOCK_IAP_REVERSE.md) now verifies a SHA-pinned third-party N12 IAP and byte-identical application relative to the original Mazda UPG. Historical TAG uncertainty is superseded for this exact loader: key plus transformed-header additive check byte, followed by masked identity. Application destination comparison is 118784 bytes and occurs after a write attempt. Marker values 6 and 0x61 inhibit initial handoff; no independent A/B fallback demonstrated. The exact candidate loader sends block request selector 02 while the audited Android host expects 08. Failed final-word verification may fall through to received-data checks; recovery is NOT qualified. The installed loader hash, actual UART exchange, independent restorable backup and exact physical compatibility remain mandatory. No live commands, images or writes.

[Stock IAP control-flow follow-up](N12_IAP_CONTROL_FLOW.md) confirms in the exact candidate instructions that the delayed countdown bypasses the initial marker check and that exhausted write/readback retries can reach completion based on received counters. The final return bypasses the intermediate destination comparison. The marker and completion indication cannot establish safe recovery or successful flash verification. No target fault injection or write is authorized by this audit.
