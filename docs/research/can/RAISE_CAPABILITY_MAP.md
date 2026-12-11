# Raise RZ-MZD05 capability map

Target: Mazda 3 BK 2007 ZJ-VE 1.4 manual, automatic climate. Firmware MZD-RZ-05-0113-N12.upg, 21916 bytes, SHA256 263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074. Source FW_DUMP job 145308428072. Installed firmware/model selection not yet verified. All findings are static; physical vehicle support is not established.

## New verification in this pass

Reconstructed initialized RAM table at 0x20000574 using repository recover.mjs, confirmed 15 entries followed by zero ID and zero pointer. Assembled selected recovered bytes using clang -target armv7m-none-eabi and disassembled with llvm-objdump --triple=thumbv7m-none-eabi. Verified offsets 0x52C–0x55B (masks 0x500=54,0x540=65), 0x1876–0x187B (0x1840=64), 0x2520–0x2541 (0x2500=26,0x2540=49), and 0x11AC–0x123F (0x1180=65,0x11C0=56,0x1200=77,0x1240=61). No new masks selected or central recovery changes.

- Dispatcher selects standard or extended ID according to IDE at RX record+8, compares exact IDs, advances by eight bytes until both ID and handler pointer are zero. Passes data pointer and DLC to handler. Unmatched IDs return. 0x7FF is an ordinary match, not wildcard; its target 0x1876 is BX LR. Fourteen functional entries and one no-op.
- CAN 0x285 sets byte 0x200003C4 to 1 and maps (data[0]&0xF0)>=0x40 to bit7 of 0x200000ED. Physical meaning not verified.
- EQ path: 0x11AC reads CAN 0x3F3 staging buffer at 0x20000412, updates bit7 of its sixth byte from RAM 0x200003CA bit0, compares six bytes with 0x20000418 using 0x1248; on difference copies via 0x1266, then sends 0x31 length6 at 0x11E0. This establishes producer-to-UART connection. A separate UART 0x90 request sends cached 0x31 data.
- Settings path at 0x120E–0x123E requires RAM 0x200003B6 nonzero (set by E2). Compares 10 bytes from 0x20001130 with 0x20000493, copies on difference, then sends UART 0x41 from 0x20001130. This condition matters for model/protocol selection.

## CAN receive map

| CAN ID | File offset | Static role | UART connection | Detail |
|---|---|---|---|---|
| 086 | 24AC | Steering angle | 29 | RAISE_CAN_086_39E_3F3_482.md |
| 285 | 2520 | Status flag | Not mapped | This report |
| 2A0 | 254C | Climate, BCD temperature | Not fully traced | RAISE_CAN_2A0_CLIMATE_FULL.md |
| 39E | 2708 | Fallback status bit | Not mapped | RAISE_CAN_086_39E_3F3_482.md |
| 3F3 | 2730 | EQ/audio | 31, six bytes | This report |
| 400 | 276C | Trip data | 40, eight bytes | RAISE_SPEED_RPM.md |
| 401 | 27E0 | INFO gate/status | Indirect CAN TX | RAISE_INFO_CAN_RESET.md |
| 433 | 2808 | Status and two numeric fields | 40 status, climate internal | RAISE_CAN_433_NUMERIC_TRACE.md; RAISE_CAN_2A0_CLIMATE_FULL.md |
| 43E | 2860 | Door/status | 40 | RAISE_CAN_433_43E_445.md |
| 445 | 28F0 | Radar candidate | 32 and 33 | RAISE_CAN_433_43E_445.md |
| 470 | 29F4 | SWC/voice/phone-related keys | 12 | RAISE_CAN_470_CLOCK.md |
| 482 | 2A20 | Settings | 41 | RAISE_CAN_086_39E_3F3_482.md |
| 48B | 2AA8 | Settings | 41 | RAISE_CAN_48B_SETTINGS.md |
| 79D | 2C58 | Service/status/GPIO | Indirect service path | RAISE_SERVICE_97_CAN_RX_XREF.md |
| 7FF | 1876 | No-op | None | This report |

## UART protocol and application features

19200 8N1, default selector2, mixed FC/FD output; E2 changes model and sets standard FD flag. Alternate 2E and fixed FD supported by transmit helper; their actual use is not established. Ordinary receive FD parser and dispatch documented in RAISE_UART_RX_STATE_MACHINE.md. Twelve receive entries: 00,06,07,26,83,84,85,90,97,D9,E0,E2. E0 no-op candidate corroborated by same block as 7FF. Service 69 identification, 97/99 service status, 9A local ADC; hidden reset sequence not a raw CAN monitor. Direct and cross-block call scans did not establish fixed 28 caller. No raw CAN forwarding established. No complete proof of absence.

| User objective | Static result | Remaining dependency |
|---|---|---|
| INFO via MODE | 06 press/release, latch and gate, 28F output | Capture installed Raise behavior and vehicle gate |
| PREV/NEXT | No native decrement established | Observe SimpleSoft gestures and actual cycle |
| Reset trip averages | Hold INFO hypothesis | Parked hardware verification |
| Trip values | 400 -> 40, mixed decoder trip interpretation | Check active profile and actual scaling |
| Door status | 43E -> 40 bit mapping | Physical identities/profile |
| Instantaneous speed and RPM | Not identified in Raise firmware | Passive MS-CAN capture and signal identification |
| Coolant temperature | No verified Raise output | Passive MS-CAN capture |
| Outside temperature | 433 -> climate A strong candidate; Android decoder supports AMB | Exact UART route and scaling |
| Cabin temperature | Not identified | Verify broadcast vs diagnostic availability |
| Steering angle | 086 -> 29 | Physical scaling and vehicle availability |

## Decision and next work

Stop repeating peripheral-driver analysis and direct literal/call scans unless a new specific hypothesis exists. The adapter receives raw records internally but filters application dispatch through the table above. For goals not covered by its current UART output, prioritize a separate listen-only MS-CAN receiver (ESP32 + suitable transceiver) alongside unmodified Raise, not firmware flashing. This is an engineering recommendation, not an approved design change. First verify the actual bus wiring, hardware and electrical levels. Existing vehicle termination should remain unchanged. Capture on a stationary vehicle first, then correlate speed/RPM only via safe logged driving with no interaction by the driver. Verify cabin sensor availability independently. Retain existing Raise for doors and other working features until substitute behavior has been validated.

No original firmware, vehicle, or MT8163 Tools changes. No hardware tests or new live traffic. Do not mistake a generic Android decoder capability for support in the analyzed vehicle-specific firmware.
