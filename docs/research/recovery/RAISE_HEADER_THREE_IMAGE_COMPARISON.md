# Three-image header comparison

Compared first 128 bytes of Mazda (21916 bytes) and VW (95996 bytes) from Actions logs, and the actual uploaded Toyota (46344 bytes) file read locally. VW second block also reconstructed from the previously verified exact 21-entry substitution map; its decoded block agrees with the previous full-image output. All headers are exactly 128 bytes.

## Confirmed cross-image invariants

All 64 positions of second block (0x40..0x7F) have an identical equality pattern in all three samples: exactly 21 distinct byte values and 21 distinct corresponding three-byte tuples. Thus a single bijective substitution relates every observed value between each pair. The Toyota sample independently confirms the pattern originally found in Mazda and VW.

First block nonzero field 0x20..0x29:
- Mazda: 66660dc666a652786621
- VW: fffdd206ffb297a7ff32
- Toyota: d7d772ced75b621dd711

For each sample, raw bytes at 0x20,0x24,0x28,0x77,0x7F are equal (66, FF, D7 respectively). The raw byte at 0x21 also equals these in Mazda and Toyota, but not VW (FD). This is a cross-block invariant, not proof that the repeated value is a cryptographic key.

## Tests performed locally

- Tested all 128 application masks on normalized first-block bytes and searched the ten-byte field for 16/24/32-bit LE/BE lengths, including exclusions of 0,4,8,16,32,64,128,132,136 bytes. No Mazda or VW matches. Toyota has four isolated 16-bit BE candidates for size minus 64 at offset 0x22, with masks 17,19,49,51, but not corroborated in the other images.
- For raw, normalized and normally decoded second-block representations, tested every additive, reversed-additive and XOR constant 0..255 followed by an arbitrary bit permutation. Compared sorted bit-column signatures (exact necessary and sufficient condition for equality up to a bit permutation). No common signature across all three samples.
- Tested nested application permutation candidates (all 128 initial masks), then additive/reversed additive/XOR constants drawn from raw and decoded ten-byte fields plus 0 and 23, followed by an arbitrary bit permutation. No common signature across all three samples. This is a limited model search, not proof against every possible nested transform.

## Conclusion

Evidence for shared header template is stronger; first/second block relationship is now a useful constraint. The first-block values could represent fields such as key material or metadata but their meaning and loader verification remain unknown. No length/checksum field established, no modified image generated, no device operations. Further research should use more independently sourced samples or inspect actual bootloader code. 
