# N12 physical continuity and stock-update route

2026-12-16. Baseline 2047526844364df2192a914e39c2e3cdb9c4f25a; offline regression #150 (49783142241) passed. User reports access to the original Raise RZ-MZD05 and a multimeter, but no programmer.

## New physical evidence (user reported, unpowered)

Five-hole header viewed from front, left to right, square pad 1; MCU numbered from pin-1 mark counterclockwise, top view.

| Pad | Resistance to ground | Direct MCU continuity | Candidate electrical function |
|---|---|---|---|
| 1 | 30 kOhm | 1, 24, 36, 48 | VDD |
| 2 | 45 kOhm | 34 | PA13 / SWDIO |
| 3 | 0 Ohm | 23, 35, 47 | GND |
| 4 | OL (infinite indication) | 37 | PA14 / SWCLK |
| 5 | 1 MOhm | 7 | NRST |

Continuity was reported as direct/short, not precision resistance. The mapping agrees with the N32G435 LQFP48 reference pinout (datasheet figure 3-3) and previous N32-compatible peripheral fingerprints; it does not identify the exact silicon. Logic supply voltage, SWD availability, debug access policy and protection are unmeasured. Do not connect a programmer supply to pad 1 based on continuity alone.

Datasheet: https://www.nationstech.com/uploads/Microcontrollers/N32G435xx_V2.5.0/2-Datasheet/EN_DS_N32G435_Series_Datasheet_V2.1.0.pdf

## Can we avoid a programmer?

Cross-checked RAISE_ANDROID_UPDATER, RAISE_IAP_STATE_MACHINE, N12_IAP_BOUNDARY, N12_IAP_VERSION_METADATA, N12_UPG_METADATA and RAISE_N32_FACTORY_ISP_AUDIT. These are existing static results, not a new hardware or binary execution.

- Stock Android updater forwards original UPG bytes unchanged; the adapter requests offset/length and reports progress/errors. Host version selectors 06/07 and replies 86/87 are identified. No generic flash readback in the traced host or application implementation.
- Original Mazda UPG is 21916 bytes; payload 21788 bytes mapped at 08002800..08007D1C (exclusive). It is not a complete backup; loader, metadata, journal and unknown settings are absent. Header roundtrip/length/additive sum do not establish acceptance or tag semantics.
- The app includes a marker write/reset path. Do not confuse an update initiation with a read-only version query. Actual loader bytes, failure recovery and acceptance of modified images remain unverified.
- Conditional Nations factory ISP is a separate alternative requiring exact silicon, accessible boot entry and transport. Its documented CRC command is not a full dump and its documented command set does not expose ordinary full flash readback.

## Next stage, without buying equipment

1. Obtain installed CANBOX application version and, if already exposed by a version-only screen, IAP/bootloader version. Prefer screenshots from normal settings; do not trigger update, select a firmware file or enter a forced update mode. If version-only UI cannot be established, stop at configuration inspection.
2. If ADB is available, record `adb shell pm path com.hcn.canupgrade`, `adb shell settings get system car_serial_baud`, and `adb shell dumpsys package com.hcn.canupgrade` (package/version fields). These commands do not open the serial port or send adapter commands. Record actual output rather than inferring UART rate from defaults.
3. Compare versions with archived Mazda image and identify independent loader/recovery evidence. No raw serial commands, second UART owner, or update attempt. A stock UPG alone cannot establish restoration after a corrupt application.

Decision: defer programmer purchase while these observations are available. A verified independent non-destructive backup/restoration route remains required before any experimental write. An exact MCU ID, full backup and recovery may ultimately require suitable SWD hardware. No firmware changes, hardware commands or installation images in this batch.
