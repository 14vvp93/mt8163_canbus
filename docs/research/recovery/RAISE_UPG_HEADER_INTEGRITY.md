# Raise UPG header and integrity investigation

Sources reconstructed from actual Actions logs: Mazda MZD-RZ-05-0113-N12.upg (21916 bytes, job 145308428072), VW-RZ-08-0040.212.04-HSE-N12-Speak.upg (95996 bytes, run 47556849192). Complete byte coverage checked. Toyota was not included in this pass.

## Full disassembly status

Run 47557614197, job 145791344645, completed successfully. Original SHA256 verified. Capstone linear Thumb sweep produced 8677 entries and 489 immediate branch candidates. Artifact 15948293418 (raise-full-disassembly.zip) contains decoded.bin, application.asm and direct-branches.json. Linear sweep includes data/literal pools and is not a complete verified CFG.

## Integrity screening

For both raw and whole_image_codec-decoded representations, tested starts 0,32,64,128 and tail exclusions 0,4,8,16,32,64. Computed byte sum (32 bits), little-endian word sum (32 bits), CRC32 IEEE, CRC16 CCITT-FALSE, XMODEM, MODBUS and ARC. Searched values in either raw/decoded first 128 bytes and final 16 bytes, both byte orders.

No direct 32-bit matches in either sample. Isolated 16-bit matches differ between samples and do not establish an integrity field. E.g. Mazda CRC16 CCITT of decoded [64:-8] matches decoded header offset40; VW does not corroborate. These tests do not exclude other ranges, algorithms, initial values, transformed fields, complements, signatures or checks in the bootloader.

For [128:end], decoded Mazda byte sum=2108935, word sum=904915066, CRC32=263492645; decoded VW byte sum=9841700, word sum=3533870082, CRC32=2725932793.

## Exact common structure of header block 0x40

Important new observation: all 64 positions in the second header block of Mazda and VW are related by a single bijective byte substitution on their 21 distinct observed byte values. No collision and no inconsistent mapping. Exact correspondence, not merely matching histograms.

Mazda -> VW:
09->31, 0B->33, 13->73, 20->79, 2E->4F, 30->89, 34->8D, 36->8F, 48->51, 4E->57, 54->95, 66->FF, 71->08, 73->0A, 80->01, 8D->D4, 8F->D6, E5->5D, EB->2B, EF->2F, F7->6F.

This establishes identical equality patterns despite very different payloads and file sizes. Suggests a shared fixed-layout structure or a common encoded template with per-image transformation. Does not establish identical plaintext, purpose, or absence of integrity metadata.

Tried all odd affine byte mappings modulo256: none matches even 55/64 positions. Tried XOR with modal byte (Mazda 36, VW 8F), then all 40320 bit permutations: best 38/64; eight equally scoring permutations. Tried every pair of additive normalization constants followed by modal-byte XOR and bit permutation, using Hamming-weight and bit-column constraints: no exact unique permutation match. Do not claim the ordinary application block codec alone resolves metadata. Tested modal-byte normalization variants with the 128 application permutations for common length and flash base values: no exact matches.

## Next

Use third sample to independently test the header equivalence pattern, investigate first-block nonzero bytes 0x20..0x29 as candidate per-image metadata or key material, and examine any factory updater parsing. Keep original header unchanged until semantics are established. No modified update image, flash operations, bootloader bypass or hardware test. Previous in-memory decoder remains valid for application bytes; acceptance of modified images is not demonstrated.
