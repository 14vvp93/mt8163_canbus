# Raise INFO mode input producers

Source: MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072, source SHA256 263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074. Flash base 0x08002780. Code addresses are file offsets. Static offline analysis, candidate block masks not cryptographically authenticated.

## CAN 0x400 cross-reference

Reconstructed blocks 0x2700:30, 0x2740:42, 0x2780:66 (decimal masks) from the original dump and independently disassembled using clang ARMv7-M and llvm-objdump. The handler at 0x276C loads state base 0x200003B4 (literal 0x27DC, previously established) and writes four INFO inputs. b is zero-indexed CAN payload.

| Mode | RAM | Producer instruction | Raw value |
|---|---|---|---|
| 1 | 0x200003E8 | 0x2786 STRH r2,[r1,#0x34] | ((b[2]&63)<<8) + b[3] |
| 2 | 0x200003D6 | 0x2794 STRH r2,[r1,#0x22] | ((b[4]&63)<<8) + b[5] |
| 3 | 0x200003D8 | 0x27A2 STRH r2,[r1,#0x24] | ((b[6]&7)<<8) + b[7] |
| 4 | 0x200003C8 | 0x2778 STRB r2,[r1,#0x14] | b[1] |

Mode 4 indicator at 0x200003C9 is b[0]&1 (0x2774). The same handler updates UART 0x40 buffer, but its byte 4 mask is 0x1F rather than the display's 0x3F; do not assume identical numerical values for all inputs. See RAISE_SPEED_RPM.md and RAISE_INFO_DISPLAY_MODES.md for original separate evidence. This does not establish instantaneous speed or RPM.

## Mode 0: UART 0x85 clock input

Reconstructed block 0x3540 mask 42 from FW_DUMP and independently disassembled using LLVM. Function starts at 0x3564 (flash 0x08005CE4). Decompressed initialized RAM using existing recovery algorithm. At RAM offset 0x53C (base 0x20000000), UART dispatch table bytes are `85 00 00 00 E5 5C 00 08`; next entry is 0x90. Thumb pointer 0x08005CE5 resolves exactly to the function. Literal at 0x357C = 0x200003B4.

- 0x3564 LDRB r1,[r0]; 0x3568 AND r1,r1,#0x7F; 0x356C CMP r1,#24; 0x3570 STRB r1,[r2,#7] only if below 24.
- 0x3572 LDRB r0,[r0,#1]; 0x3574 CMP r0,#60; 0x3578 STRB r0,[r2,#8] only if below 60.
- 0x357A BX LR. Invalid fields leave their previous values individually. First byte bit7 is ignored by this function.

The two destination bytes are exactly 0x200003BB and 0x200003BC, read by INFO mode 0 as separate two-digit values. The independent 24/60 bounds strongly identify hour/minute data, not trip telemetry. Initial bytes are both zero. This identifies one writer, not necessarily all writers; actual Android clock command generation remains to be traced. A scan of selected blocks for narrow immediate store shapes and all masks for aligned literals did not establish other direct writers; computed pointers, wide stores and unresolved blocks remain possible.

## Result

All five display modes now have a recovered input producer: mode 0 from UART 0x85; modes 1–4 from CAN 0x400. The data source and rendering cross-references are established at instruction level; exact physical labels and units for modes 1–4 still need decoder correlation and capture. Next trace the segment buffer consumer at 0x20001156/0x20001148 and Android sender of UART 0x85. No changes to adapter firmware, recovery map, MT8163 Tools or vehicle; no hardware tests or transmitted frames.
