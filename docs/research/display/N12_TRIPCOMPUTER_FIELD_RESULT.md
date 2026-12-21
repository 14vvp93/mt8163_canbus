# TripComputer field result — 2026-12-21

Owner tested V0113 bench candidate #107 (c186b7c, 27740-byte UPG, SHA256 fcc9146af5e9f3522c5bfafef0de66dd51b7cf4c6af4278446ac0b6194adfd90). Owner reported successful Python updater transfer and repeated flash. No independent flash readback.

Confirmed on Mazda 3 BK: long MODE enters on release and displays TripComputer; short MODE exits; automatic 10-second exit works; NEXT in mode does not change music. With ignition ON, NEXT does not change OEM trip computer page. Earlier apparent intermittent entry was resolved by releasing MODE. Reset gesture not independently confirmed.

Preserve working mode, text and media routing. Remaining failure is downstream of mode entry; NEXT suppression does not prove INFO pulse generation or transmission. Audit gesture action, pulse queue, qualification, stock 28F template and actual enqueue bytes. Compare D4 baseline and press/release against documented OEM captures. Prefer firmware UART telemetry of actual scheduler record and acceptance, not ESP32 unless necessary. Queue acceptance is not physical CAN acknowledgement. No firmware change or deployment approval in this record.
