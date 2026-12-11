# CAN 0x433 numeric fields: consumer trace

Firmware MZD-RZ-05-0113-N12.upg. Source FW_DUMP job 145308428072. Flash base 0x08002780. All code addresses below are file offsets. This pass only studies firmware.

## Rechecked producer with LLVM

The candidate blocks 0x2800 mask 44 and 0x2840 mask 27 were re-disassembled using clang ARMv7-M and llvm-objdump. The literal at 0x2858 is 0x200003B4. Instructions 0x2824–0x283E confirm:
- LDRB r1,[r0,#5]; LDRB r2,[r0,#6]; LSLS r1,#6.
- ADD.W r3,r1,r2,LSR #2; LSRS r2,#2; ADDS r3,#40.
- ADD.W r1,r1,r2,LSL #1; ADD.W r2,r4,#25.
- STRB r3,[r4,#14]; SUBS r1,#40; STRB r1,[r2].

Both stored values are 8-bit. Set x=(data[5]&3)*64 and y=data[6]>>2. Then A=(x+y+40)&255, B=(x+2*y-40)&255. Upper six bits of data[5] do not influence the stored results. Neither signedness nor units are established. The two fields start at zero in the recovered initial RAM. No evidence here that either is measured cabin temperature.

## Downstream search

All 128 masks of each block from 0x200 to 0x53BF were scanned for aligned literal words 0x200003C2 and 0x200003CD; neither exact literal was found. This does not rule out computed addresses or unaligned data. Scanned 122 previously selected/candidate blocks for halfword-aligned LDRB immediate instruction shapes at offsets 14 and 25 (relative to a possible structure base). Result: 0 matching instruction shapes. This is not a complete data-flow analysis: it misses indexed loads, wider reads, computed pointers, and unresolved blocks. No verified reader of either field or UART mapping recovered.

The established UART 0x40 payload at 0x2000044E (8 bytes), 0x41 payload at 0x20000493 (10 bytes, sent from copied RAM 0x20001130), and 0x31 payload at 0x20000418 (6 bytes) do not directly overlap 0x200003C2 or 0x200003CD. Copying or converting these bytes elsewhere remains possible.

## Additional recovered routine

LLVM disassembly of file 0x12AC–0x137E using candidate masks 0x1280:71, 0x12C0:72, 0x1300:60, 0x1340:52 yields coherent cross-block branches, calls and register preservation. Three new candidate blocks. Literal 0x1380 is 0x200003B4; 0x1388 is 0x20001156; 0x138C is 0x08007B3C.

At 0x12B2–0x12C0: checks RAM base+1, sets it to one if needed, reads base+0x13 and calls 0x112C. At 0x12D4–0x12E4: byte counter base+4 increments until 30. Before threshold, copies 12 bytes of flash data to 0x2000113A. At threshold, loops over 12 bytes from RAM 0x2000045E into 0x2000113A, replaces zero values with 0x20 in both buffers. Calls 0x16B8, 0x176C, 0x1C00, 0x1C7C with r0=15. At/after threshold the alternative path calls 0x1900 and may call 0x1390 based on base+5 bit0; counter wraps after 9. Actual call frequency is not established. These paths don't directly read the two 0x433 fields. The buffers appear to carry display data (space substitution), but downstream function semantics require additional work.

## Limits

No confirmed new temperature or speed field. The two 0x433 values are separate from the direct door/status buffer update. The three newly recovered candidate blocks are not promoted into the central map. No adapter firmware modification or vehicle testing.
