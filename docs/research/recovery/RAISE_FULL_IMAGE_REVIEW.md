# Full image review, MZD-RZ-05-0113-N12

Original 21916 bytes reconstructed from public Actions job 145308428072. Decoder whole_image_codec.mjs used on all 343 blocks. Exact roundtrip verified. No original image modified.

## New checks
- Full decoded image contains MZD-RZ-05-0113-N12 at file offsets 0x1881 and 0x53F4. Another string at 0x18A0 is VWNZ000-XP38400-VW00001-Cust000-Prt0000-171111a-V001111. This is embedded identification, not evidence of selected UART rate.
- All halfword-aligned application positions 0x200..0x53BF screened for BL/B.W immediate forms: 486 in-range candidate edges to 187 distinct targets. Literal pools can produce false positives; these are not function counts or complete CFG.
- Direct candidates to UART TX 0xDFC: 0x9A4, 0xA20, 0x10A0, 0x10B2, 0x10C2, 0x1100, 0x11E0, 0x120A, 0x123A, 0x12A0, 0x2966, 0x29E8, 0x35A2, 0x3FA6, 0x4390, 0x4804, 0x51D8, 0x5278, 0x5282, 0x52E8. No extra direct climate TX site identified.
- LLVM disassembly executed locally on decoded excerpts (0x52C..0x5BB, 0x1000..0x119F, 0x1DA0..0x1E5F, 0x4F80..0x4FBF). Confirms previous queue consumer and dispatcher, and the 0x1E08 climate status routine. 0x1012 tail-branches to 0x1E08 after calling EQ/settings routine 0x11AC and routine 0x12AC. 0x1E08 compares A with A+4 via 0x248, copies A on change, maps status bits into 0x200003C7. It does not call UART TX. Exact second 0x433 numeric consumer remains unresolved.
- CAN consumer 0x560 calls dispatcher 0x52C at 0x5A6 after pop and zero-fill; scheduler calls consumer at 0x4F90. This is a candidate observation point for future passive, rate-limited telemetry extension (not a patch yet).
- No contiguous identical-byte run >=24 in decoded bytes from file offset 0x80 onward. This does not prove that unused executable space is absent. No safe code cave established.
- Full-image disassembly workflow added in .github/workflows/raise-full-disassembly.yml, commit 5a3ff40. It verifies original SHA256, uses recovered codec, generates linear Thumb sweep and immediate branch index. Literal pools and compressed data require classification before claiming full CFG.

## Limits
No verified additional instantaneous speed/RPM or cabin temperature output; no firmware checksum or bootloader acceptance established. The whole image can now be decoded, but the first 128 bytes remain semantically unknown. No patch, flashing, hardware operation or change to MT8163 Tools. Future work: classify full listing and compare metadata across samples, check actual executable bounds and flash layout, then plan a bounded passive telemetry addition.
