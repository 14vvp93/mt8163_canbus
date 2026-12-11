# Raise MZD05 firmware: speed and RPM investigation

Firmware: MZD-RZ-05-0113-N12.upg, 21916 bytes, SHA256 263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074.
Source: public_worker Actions job 145308428072, FW_DUMP records. Static analysis only.
Flash mapping: file offset + 0x08002780. Thumb function pointers have bit 0 set.

## Recovered CAN receive dispatch table

Recovered initialized RAM at 0x20000574, 15 entries (ID, handler pointer). Address column clears Thumb bit.

| CAN ID | Handler | File offset |
|---|---|---|
| 0x086 | 0x08004C2C | 0x24AC |
| 0x285 | 0x08004CA0 | 0x2520 |
| 0x2A0 | 0x08004CCC | 0x254C |
| 0x39E | 0x08004E88 | 0x2708 |
| 0x3F3 | 0x08004EB0 | 0x2730 |
| 0x400 | 0x08004EEC | 0x276C |
| 0x401 | 0x08004F60 | 0x27E0 |
| 0x433 | 0x08004F88 | 0x2808 |
| 0x43E | 0x08004FE0 | 0x2860 |
| 0x445 | 0x08005070 | 0x28F0 |
| 0x470 | 0x08005174 | 0x29F4 |
| 0x482 | 0x080051A0 | 0x2A20 |
| 0x48B | 0x08005228 | 0x2AA8 |
| 0x79D | 0x080053D8 | 0x2C58 |
| 0x7FF | 0x08003FF6 | 0x1876 |

0x201 is not in this recovered table. This is not proof that no other processing path exists. 0x7FF semantics remain unverified (possible sentinel/default).

## CAN 0x400 to UART 0x40

Recovered blocks at 0x2740, 0x2780, 0x27C0 (permutation masks 42, 66, 42).
Let b[0..7] denote CAN payload.

- RAM 0x200003C9 = b[0] & 1
- RAM 0x200003C8 = b[1]
- RAM 0x200003E8 (u16) = ((b[2] & 0x3F) << 8) | b[3]
- RAM 0x200003D6 (u16) = ((b[4] & 0x3F) << 8) | b[5]
- RAM 0x200003D8 (u16) = ((b[6] & 7) << 8) | b[7]

UART output buffer at 0x2000044E:
- byte 0: preserve bits 1..7, replace bit 0 from CAN b[0]
- bytes 1..3: b[1..3]
- byte 4: b[4] & 0x1F
- byte 5: b[5]
- byte 6: b[6] & 7
- byte 7: b[7]

At file offset 0x1202: load RAM base from literal 0x1240 (0x200003B4), add 0x9A to obtain 0x2000044E; set r2=8, r0=0x40, call 0xDFC (0x0800357C). Preceding code compares and copies an 8-byte buffer. Another call at 0x10A0 sends the same payload. AutoCAN Mazda_RaiseDataDecorder.readCarInfo interprets FC 0x40 as average speed, current and average fuel consumption, and range; this is not instantaneous speed/RPM. Old Mazda FD decoder treats 0x40 as door status.

## Other recovered evidence

CAN 0x285 handler at 0x2520 uses high nibble of input byte 0 and compares to 0x40, updates a bit in a status byte; no instantaneous speed/RPM conversion established.
CAN 0x401 handler at 0x27E0 sets RAM 0x200003CF to 1 and maps input byte 3 bit 1 to a status flag. Its semantic meaning requires more analysis.

UART send helper at 0xDFC:
- Mode 1 (RAM 0x20000504): 2E ID LEN DATA CS; CS = ~(ID+LEN+sum(DATA)) & 0xFF.
- Mode 2, normal path: FC (LEN+3) ID DATA CS for selected IDs including 0x40; CS = (LEN+3+ID+sum(DATA)) & 0xFF. For 8 bytes the length is 0x0B, not 0xF9. Other modes/special branches differ.
- Confirmed calls by matching instruction sequences: IDs 0x12, 0x29 (adjacent tail call, prior analysis), 0x31, 0x32, 0x33, 0x40, 0x41. Additional candidate calls exist; not a complete TX table. No confirmed 0x16 speed/RPM output in the recovered calls.

## Conclusion

No confirmed instantaneous speed or RPM path in this Raise firmware. SimpleSoft Mazda14 AutoCAN has an explicit 0x16 decoder, but physical support on RP5-MZ-002 is still unverified. Do not use average speed as instantaneous speed, or assume a common system property is populated from CAN. Continue analysis of remaining handlers and alternate paths; later validate using passive traffic captures. No changes to firmware or MT8163 Tools.
