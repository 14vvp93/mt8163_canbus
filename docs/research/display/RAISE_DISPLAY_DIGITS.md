# Raise display digit encoding

Source: MZD-RZ-05-0113-N12.upg, 21916 bytes, FW_DUMP job 145308428072, SHA256 263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074. Addresses are file offsets unless explicitly RAM addresses. Flash base 0x08002780. Offline analysis only.

Reconstructed candidate masks and checked Thumb instructions using clang/llvm-objdump:
- 0x1680:54, 0x16C0:93, 0x1700:64, 0x1740:54
- 0x1780:94, 0x17C0:72, 0x1800:60
- 0x1C00:66, 0x1C40:37, 0x1C80:57, 0x1CC0:31
- 0x1900:57 (prefix only)

The four routines accept a digit selector in r0. For values 0..9 they read a lookup byte at 0x200003B4+0xB8+selector. Independently reconstructed RAM initialization at 0x2000046C gives 3F 18 76 7C 59 6D 6F 38 7F 7D. Popcount pattern 6,2,5,5,4,5,6,3,7,6 is consistent with seven-segment digit encoding. These are logical segment positions, not confirmed physical LCD locations.

## Bit mapping
Notation source bit -> destination byte offset.bit; each write preserves other bits.
- 0x16B8: saves selector at 0x200003BD. Destination base 0x20001148. Bits 0..6 -> offsets 1,4,6,5,2,0,3, all bit 4.
- 0x176C: saves selector at 0x200003BE. Destination base 0x20001148. Same offsets, all bit 3.
- 0x1C00: saves selector at 0x200003BF. Destination base 0x20001156. Bits 0..6 -> 2.0,3.3,0.4,0.3,2.2,2.1,2.3.
- 0x1C7C: saves selector at 0x200003C0. Destination base 0x20001156. Bits 0..6 -> 1.0,2.4,0.1,0.0,1.2,1.1,1.3.

Selectors >9 clear the corresponding seven bits except selector 10 leaves one bit on (first two routines: offset 3; last two: offset 2 bit3 or offset 1 bit3). Selector 15 therefore blanks the digit. This explains calls with r0=15 in prior trace 0x12AC. The 0x1900 prefix clears selected bits of a buffer; literal targets and full routine not resolved. No confirmed link to CAN 0x433 numeric fields or UART speed/temperature. No firmware modification. Mask choices are evidence-backed local candidates, not globally verified; not promoted to central map.
