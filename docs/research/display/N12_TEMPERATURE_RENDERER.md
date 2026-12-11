# Stock 1570 temperature renderer

## Evidence

Original MZD-RZ-05-0113-N12.upg, archived FW_DUMP job 145308428072 (job identifier). Source archive reports SHA-256 263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074. Recovered the 21916-byte dump from FW_DUMP lines; decoded the relevant blocks using normalized byte popcount masks and the recovered bit permutation (whole_image_codec.mjs). Local clang ARMv7-M and llvm-objdump disassembly of the contiguous 328-byte excerpt 1570..16B7. Excerpt SHA-256 e1d0972dfc7600ae1b88885cdfd60dc63d8f01aaf268befc3c28484afa560b94. Full-file digest was not recomputed in this batch.

Block offsets/masks: 1540=67, 1580=87, 15C0=64, 1600=100, 1640=55, 1680=54 (decimal masks).

## Exact raw byte behaviour

- 1574 loads RAM 20001156 via literal 16B0. 1576/1586/158A compare FE/00/FF. 157C clears indicator byte 13 bit 1; 1580 clears byte 6 bit 3.
- Ordinary values 1..253: 158E..15B4 selects table indices raw/20, (raw/2)%10, (5*(raw%10))%10. The last is 0 for even and 5 for odd. 15B8..15C2 sets indicator byte 13 bit 1 and byte 6 bit 4; byte 6 bit 3 remains clear.
- FE: 1692..1698 selects 14,14,14. 00: 169A..169E selects 14,10,11. FF: 16A8..16AE selects 14,12,13. All sentinels clear indicator byte 13 bit 1 and byte 6 bits 3/4 at 16A0..16A6.
- 15C4..15CA: subtract 14 from indicator base, yielding segment base 20001148; lookup table pointer from literal 16B4 = 2000046C.
- 15CC..160C: first glyph bits 0..6 -> segment byte offsets 1,4,6,5,2,0,3, destination bit 0.
- 1612..1644: same offsets, destination bit 2 for second glyph.
- 1648..168C: same offsets, destination bit 1 for third glyph. All other bits are preserved.

Table from prior recovered RAM initialization: 3F 18 76 7C 59 6D 6F 38 7F 7D 07 4E 5B 18 00 04. Selector 14 is blank. 00/FF plausibly mean LO/HI based on host decoding; physical symbols not tested. FE blanks the three glyphs. These are raw sentinel values, not numeric 0 or 127.5 Celsius.

## Boundary and tests

n12_temperature_render takes a raw uint8_t and two distinct qualified 14-byte buffers. It does not interpret Celsius, transmit data or choose between ambient and setpoint. All 256 values are modelled, including >99, as the actual routine uses UDIV on the byte argument. Negative ambient conversion may wrap or collide with sentinels; no signed-temperature claim. The previous limited n12_temperature_digits helper remains a bounded model. No automatic snapshot overlay until source validity and selection are established.

Tests: 256 raw arguments x 256 uniform initial patterns, independently mapped per-glyph BFI oracle, plus null guards and coexistence with bits 3/4 from earlier digit routines. Cortex-M4 compilation includes the new helper. Not a physical LCD validation.
