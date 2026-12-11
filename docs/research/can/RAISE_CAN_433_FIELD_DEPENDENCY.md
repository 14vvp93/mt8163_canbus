# CAN 0x433 numeric field dependency

Reopened original FW_DUMP job 145308428072, recover.mjs and whole_image_codec.mjs, decoded original application. Actual local clang ARMv7-M assembly of byte excerpts and llvm-objdump disassembly of 0x2808..285F, 0x1248..12AB, 0x29F4..2A1F and 0x5000..5033. All addresses are file offsets unless RAM explicitly specified.

## Producer proof

0x2824..283E reads b5 and b6, shifts b5 left 6, adds b6 shifted right 2, then stores the two expressions truncated to bytes at RAM 0x200003C2 (A) and 0x200003CD (B):
x=(b5&3)*64, y=b6>>2
A=(x+y+40)&255
B=(x+2*y-40)&255

Define z=(A-40)&255. Since x is a multiple of 64 and y is 0..63, z=x+y and y=z&63. Therefore B=(z+(z&63)-40)&255. B is a deterministic function of A. This rules out B as an independently encoded cabin temperature measurement, although its downstream application purpose remains unknown. All 65536 b5/b6 combinations checked with JS; 256 distinct A, 128 distinct B, zero conflicting B values for any A. This is an algebraic and exhaustive digital proof, not a physical calibration.

## Nearby references

Full decoded-image halfword scan for immediate byte loads with offset 25 (base 0x200003B4 hypothesis) found no matching 16-bit or unsigned immediate 32-bit LDRB encoding. Two STRB16 matches were found at 18E4 (string bytes, false positive) and 195A (not resolved here). Actual producer uses computed pointer at 2836, demonstrating why this scan alone cannot establish absence of other consumers.

Aligned literal range 0x20000300..0x20000420 and PC-relative LDR scans found nearby 0x200003CC at literal 12A8, referenced 127C/128C/129C. Actual disassembly: 127C routine compares one byte at CB with CC via 1248, copies CB to CC via 1266 only if changed, tail sends UART 12 with one byte from CC. 29F4 handler for CAN470 extracts bits1..2 of data[6], maps 0/1/2/3 to 00/30/31/08 and writes CB, then tail calls 127C. Thus nearby CC literal does not establish CD consumer. Startup 500A passes CA to 36F8, a persistence-related routine; no conclusion about indirect access to CD from this alone. Full alias/data-flow analysis not completed.

## Conclusion

No independent new cabin sensor field from the pair. Keep ambient candidate scaling and actual hardware availability separate from this proof. No original firmware changes, UART or CAN transmissions, or device tests. Next prioritize passive candidate capture or BK-specific HVAC diagnostic capability evidence instead of assigning a second temperature to CD.
