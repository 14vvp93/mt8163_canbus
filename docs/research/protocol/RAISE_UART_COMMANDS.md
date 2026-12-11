# Raise MZD05 — UART receive command table

Source: firmware MZD-RZ-05-0113-N12.upg, SHA256 263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074, FW_DUMP in job 145308428072; AutoCAN 41.0.1.20260427. Static analysis only. Recovered initialized RAM table at 0x2000050C. Thumb bit cleared below; file offsets use flash base 0x08002780.

| ID | Handler | File offset | Interpretation |
|---|---|---|---|
| 00 | 0800558C | 2E0C | Clears/fills text-like buffers; partial |
| 06 | 080055E0 | 2E60 | Virtual keys and associated flags |
| 07 | 080056EC | 2F6C | Display text; matches Android radio/media text |
| 26 | 08005774 | 2FF4 | Bitfield updates; semantics incomplete |
| 83 | 08005840 | 30C0 | Vehicle setting selector; partial |
| 84 | 08005C24 | 34A4 | Audio/EQ settings; partial |
| 85 | 08005CE4 | 3564 | Clock hour/minute |
| 90 | 08005D00 | 3580 | Data request selector |
| E0 | 08003FF8 | 1878 | Android climate-control command; firmware candidate is immediate return |
| E2 | 08005DA4 | 3624 | Model configuration |
| 97 | 08005D2C | 35AC | Service command; incomplete |
| D9 | 08005D70 | 35F0 | Service command; incomplete |

## New verified or strongly supported findings

- 0x85, recovered block 0x3540 mask 42: reads first byte, masks 0x7F, checks hour <24, stores at base 0x200003B4+7; reads second byte, checks minute <60, stores at base+8. Android sendTimeInfo (RZC_Old_MZD_Decoder lines 1345–1379) sends LEN=5, ID=85, hour (bit7 marks 12-hour format), minute; only when minute changes.
- 0x90, recovered block 0x3580 mask 89: compares first payload byte to 0x31 and 0xD9. 0x31 branch sends command 0x31, 6 bytes from RAM 0x20000418, via send helper 0xDFC. Other branch invokes routines not yet semantically resolved. No evidence for request of speed, RPM or cabin temperature.
- 0xE2, recovered block 0x3600 mask 85: handler at 0x3624 loads payload[0], stores it at RAM 0x200003B4, sets RAM 0x200003B6 to 1, returns. RZC_Old_MZD_Decoder.sendCarType (771–781) sends LEN=4, ID=E2, payload=1 for model 1877, otherwise 0. This links Android model selection to firmware state.
- 0xE0, recovered candidate block 0x1840 mask 64: instructions at 0x1876/0x1878/0x187A are BX LR (70 47). The table points at 0x1878, suggesting the particular firmware has a no-op climate-control handler despite the generic Android UI sending climate control commands. Treat as strong candidate, not hardware-verified.
- 0x07: Android USBMusicInfo and RadioInfo (1282–1323) send ASCII display text, buffer length 17 with ID 07 at index 1. Firmware uses text buffers and initialized CAN structures 0x290–0x292 containing Raise branding. Exact segmentation and length conventions still need verification.
- 0x06: old decoder virtual buttons (195–301), MIN/HOUR/CLOCK/INFO/OUTSIDETEMP. INFO uses payload 00 80 for press and 00 00 for release; repeat loop stops on release/cancel. Firmware command handler modifies mode counter and CAN 0x28F structure (previous analysis).

## FD standard framing

PacketManager.packHead_FD_Standard, lines 488–499, prepends FD and appends sum of all provided bytes modulo 256. Caller includes length byte. Examples for offline parser tests only:
- INFO press: FD 05 06 00 80 8B
- INFO release: FD 05 06 00 00 0B
- EQ data request: FD 04 90 31 C5 (derived, not captured)
- Clock at 10:17 in 24-hour format: FD 05 85 0A 11 A5 (derived, not captured)

The firmware's own TX path may use FD or FC and different framing/checksum modes. Do not assume symmetry. Unknown service commands must remain untested on a live vehicle until semantics are established.

## Limitations

All 12 dispatch entries recovered, but not all handler functions fully decoded. No live CAN/UART capture, no actual command execution, no modifications to adapter firmware or MT8163 Tools. Next step: offline protocol implementation and tests, plus resolve mode-specific framing and remaining firmware paths.
