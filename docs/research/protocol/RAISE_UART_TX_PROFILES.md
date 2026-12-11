# Raise UART TX profiles and climate buffer cross-references

Source MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072. File offsets throughout. Offline static analysis.

## Verified transmit framing

Reassembled previously selected blocks 0xDC0:49, 0xE00:60, 0xE40:73, 0xE80:93, 0xEC0:70, 0xF00:64 (decimal masks) with clang ARMv7-M and disassembled with llvm-objdump. Contiguous instructions at 0xDFC–0xF23 establish four transmit formats. Let N be payload length, ID be command, S be sum of payload bytes; checksum arithmetic modulo 256.

| Selector | Condition | Frame |
|---|---|---|
| RAM 0x20000504=1 | any ID | 2E ID N DATA ~(ID+N+S) |
| selector=2 | RAM 0x200003B6 nonzero | FD (N+3) ID DATA (N+3+ID+S) |
| selector=2 | RAM 0x200003B6 zero, ID=28 | FD DATA S |
| selector=2 | RAM 0x200003B6 zero, ID in 11,12,32,40,7D,24,41,33,29 | FC (N+3) ID DATA (N+3+ID+S) |
| selector=2 | RAM 0x200003B6 zero, other ID | FD (N+3) ID DATA (N+3+ID+S) |

Other selectors return without enqueueing. The fixed FD path omits both command and length and checksums only payload. The complete outgoing frame is assembled at RAM 0x20000D48 and queued through 0x2D04 with queue base 0x20000CFC. Initial RAM selector=2, flag 0x200003B6=0. Prior recovered E2 handler sets that flag to 1, so the initial mixed output profile can switch to standard FD. This is a format switch, not evidence of a different baud rate or of additional raw CAN access. The actual AutoCAN initialization sequence on the device is unknown.

## Climate cross-references and limitations

All 128 permutations of all blocks scanned for aligned literals:
- RAM 0x200003FC (climate A): 0x1510, 0x1E5C, 0x2704.
- RAM 0x20001164 (climate B): 0x2700 only.
- RAM 0x200003CD (second 433 numeric field): no aligned literal match.
- RAM 0x20000D48 (TX staging): 0xED8, 0xF20.
- RAM 0x20000CFC (TX queue): 0xBCC.
Direct in-block BL/B.W target scan to 0xDFC and 0xEE0 did not establish a caller with immediate 0x21, 0x27, or 0x28 in preceding 20 bytes. This is a limited heuristic, excluding cross-block instructions and computed command arguments; it is not proof of absence.

Local disassembly of 0x14C0 mask37 and 0x1500 mask60 shows coherent segment bit updates and return, followed by literals 0x200003FC and 0x20001156. The literal association suggests a display routine, but its beginning must be reconstructed to prove data flow. The candidate decode of 0x1E00 mask57 has invalid instructions and cannot support a confirmed consumer; leave that block unresolved. No new direct reader of 0x200003CD established by the immediate-offset scan.

The special 0x28 fixed FD format is compatible in principle with the Android mixed FD/FC climate decoder, but its actual payload source and length have not been established from this pass. Do not equate it to either climate buffer without tracing the caller. No new cabin temperature, speed or RPM evidence.

## Next
Recover full caller of special ID 0x28 or any computed-ID path, trace segment routine beginning, verify exact climate output mapping and unresolved 0x433 field. Reconcile offline encoder/parser tests with the now established profile selector. No hardware tests or original firmware modifications.
