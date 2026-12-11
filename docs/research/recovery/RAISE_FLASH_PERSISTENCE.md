# Persistent Flash record ring and page boundaries

Source MZD-RZ-05-0113-N12.upg, reconstructed from Actions job 145308428072, decoded with whole_image_codec.mjs. Local LLVM disassembly actually performed on decoded excerpts 0x36C0..0x383F, 0x3840..0x38A7, 0xF58..0xF9B and 0x3D20..0x3D5F. File offsets used below.

## Record ring

- 0x3744 compares four bytes at RAM 0x20001175 with incoming data, updates on difference, increments record index at 0x20001174. On index >=64, resets index to zero and calls erase-range helper 0x37A4 with flash start 0x0801F000 and size 0x1000. At 0x3780 computes address 0x0801F000 + index*64. Computes additive checksum over first 48 bytes of RAM record 0x20001170 using 0x36E0, stores 32-bit sum at offset 0x30, then calls write helper 0x3856 with 13 words (52 bytes).
- 0x37A4 iterates flash erasure in increments of 1<<11 bytes and count size>>11. This confirms firmware's intended 2KiB page granularity, not physical identification of exact chip.
- 0x37DC scans indices 64 down to 1 relative to literal 0x0801EFC0 (actual first slot 0x0801F000, last slot 0x0801FFC0). Reads 13 words into RAM 0x20001170 via 0x3840. Validates start word 0x5A5A5A5A, word at +0x2C 0xA5A5A5A5, and additive sum of first 48 bytes equals word +0x30. Returns first valid record found during descending scan. The literal 0x0801EFC0 is an arithmetic base, not evidence of stored data below 0x0801F000.
- 0x36F8 loads record at initialization; if none found, clears 52 bytes, initializes magic words and sets index 64 before calling update path. Startup caller 0x500C; UART 0x84 handler also calls update path at 0x34FE. Specific meanings of the four updated bytes remain unverified.
- 0x3840 copies words from flash; 0x3856 programs one word per iteration using 0x3A58. These helpers have no relation to package-header decoding or its unknown 16-bit field.

## Record layout

+0x00 magic (u32), +0x04 index (u8), +0x05 four updated bytes, +0x09..0x2B unspecified, +0x2C magic (u32), +0x30 additive sum (u32), +0x34..0x3F outside the 52-byte programmed record. 64 slots *64 bytes =4096 bytes.

## Important overlapping reference

0x0801F800 is also referenced by update/reset routine 0xF58 and initialization routine near 0x3D20. Actual disassembly confirms both use the same flash programming/erase helper family as persistence. This address lies inside the second page of the ring (slot index32). Do not assume it is an independent permanently reserved page or that ring/boot-marker coexistence is harmless; exact lifecycle requires bootloader and installed hardware. No update command issued.

## Consequence

Application ends at 0x08007D1C exclusive; next 2KiB page boundary 0x08008000. The numerical interval to 0x0801F000 is 94208 bytes (92 KiB), but not confirmed free or loader-writable. For planning retain conservative upper bound 0x0801E800 (90 KiB interval), pending actual flash contents, MCU and bootloader constraints. No modified image generated, no hardware actions, no changes to MT8163 Tools. Next: inspect UART TX buffering and capacity; do not treat static address budget as permission to flash.
