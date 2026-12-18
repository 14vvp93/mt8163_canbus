# Stock Raise N12 vehicle output paths — ACC / reverse investigation

Source: the pinned 21916-byte MZD-RZ-05-0113-N12 original UPG, SHA256 263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074. Verified original instruction bytes, initialized dispatch table and direct Thumb branch targets with tools/reverse/audit_vehicle_outputs.mjs. All code offsets below are file offsets, flash base 08002780. This is a static research result, not physical pinout or a deployable image.

## Confirmed digital paths

| Source | Raw state update | Scope |
|---|---|---|
| CAN 433 DLC normal B3 bit1 | RAM 200000EB bit2; sets seen-433 flag 200003D0 | 2808..2856 |
| CAN 39E B2 bit7 | same EB bit2 only while seen-433 flag is zero | 2708..2726 |
| CAN 79D B0 bit2 | same EB bit2 plus immediate PC13 set/reset | 2C58..2CD8, skipped if EC bit7 set |
| CAN 285 B0 high nibble >= 4 | RAM 200000ED bit7 | 2520..253E |
| CAN 401 B3 bit1 | RAM 200000ED bit6 | 27E0..2800 |

0x79D is in the actual stock dispatch table, not established as a naturally broadcast BK signal. Its handler also writes EB bits 3, 1, 0 from B0 bits 0, 1, 6, respectively; B0 bit2 updates PC13. Do not emit or request this frame. Handler sets 20000404 bit0 even if EC7 prevents status/GPIO updates; isolated regression models only the listed output-related state. Stock RX zero-padding semantics apply to short frames; a new research decoder should qualify DLC separately.

### PB0: delayed logical output

0x4FB0 reads EB bit2, GPIOB base 40010C00, counter byte 2000004C. Clear: immediately zero counter and call reset helper 187C with mask 1. Set: increment the counter while <40, returning without writing GPIO; once counter is >=40 call set helper 3D16 with mask 1. Starting at zero, first set occurs on the 41st invocation. No wall-clock claim based on this threshold alone.

Caller 101C invokes 4FB0 at 1030 in normal EC7=0 branch; conditional 4F1E dispatch from EA bit2 follows the previous scheduler audit. Prior nominal timer analysis suggests 10-tick event; event flags can coalesce. No actual vehicle timing or electrical polarity measured.

### PC13: immediate logical output, and PB13

At 2C98..2CB8 the 79D B0 bit2 branch calls set/reset helper with GPIOC 40011000 and mask 2000. Startup/reset 50C0..50DC drives PB0 low, PC13 low, PB13 high. PC13 also has the separate 12CA set path, so it is not exclusively owned by 79D. Existing GPIO audit also records a separate PB0 set/reset path at 513C/516C under EB bit3. Neither path should be assigned a physical signal solely from its GPIO level. GPIO outputs may drive inverting transistors or other output stages.

The 285/401 ED flags are distinct from EB2. Direct literal references alone do not rule out computed-pointer consumers. A direct CAN285 -> physical ACC pin relationship is not established. No exact mapping from these logical GPIO names to the 20-pin external connector, no measured voltage/current or physical polarity. The adapter's advertised ACC and reverse features are not proof of those assignments.

## Next target evidence (no writes)

- Work with the actual Raise connected normally. Confirm connector orientation and labels from the actual harness; avoid guessing based on generic CANBOX pinout.
- With power off, trace candidate MCU nets to output-stage components and the harness using continuity only as applicable; do not infer direct continuity through a transistor or diode. Exact MCU pin numbering remains provisional.
- Under normal stationary vehicle operation, compare the known harness ACC/REVERSE/ILL signals with key/lighting/reverse states using a suitable high-impedance measurement and the existing stock connection. No direct 12 V to ESP32 or MCU pins; no wiring changes while powered. Reverse test only with engine stopped where supported, vehicle stationary and secured.
- Independently collect passive MS-CAN for each action with ESP32 under its own electrical safety gate; include CAN285, 401, 433, 39E, 79D if seen, but also all unknown IDs. Align marked tests with output observations. Do not inject test frames or substitute GPIO signals to trigger the radio.
- Decide whether ACC and reverse can be recreated from verified passive data or whether stock Raise must retain electrical output ownership. Until then, preserve Raise for camera/power and use ESP32 as a parallel receiver.

External reference: https://manuals.plus/ae/1005002717528062 shows generic head-unit REVERSE/ACC/BRAKE connections for a listed RZ-MZD05 product; it is not a verified 20-pin decoder socket assignment. No connection to any unverified pin is recommended.

Regression: 11 original byte-range anchors, 5 original callback addresses, 9 direct branch checks, 524288 exhaustive narrow flag-transition assertions plus counter threshold, gate, reset and SHA rejection. Not CPU emulation, not proof of electrical behavior. No production changes, UPG, writes, CAN/UART transmissions, or vehicle operations.
