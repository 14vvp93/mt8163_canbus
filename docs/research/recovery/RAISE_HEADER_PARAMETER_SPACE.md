# Header parameter space and remaining ambiguity

Reopened recover.mjs, whole_image_codec.mjs and verify_header.mjs. Reconstructed Mazda and VW from original Actions log byte records and independently reopened the actual Toyota upload locally. Toyota SHA256 4209c9e5a7d7531993443f917a93446871e1f5f0a310328d7dfdf87809523ad8 verified, size 46344, length 46216, decoded payload sum 4044123, mask113, key32, tag230. Identity at file 0x18A0 matches header exactly.

## Isolated header experiments (in memory only)

For each original header, the known first eight metadata bytes and identity were held fixed. Tested every 8-bit key with the original tag and every 16-bit tag with the original key, separately, using the recovered inverse permutation and additive transform. Mask derived from the Hamming weight of the 74 shifted active bytes. Then parsed each isolated 128-byte header and checked recovered parameters and all metadata and identity bytes. No executable payload attached, no modified image emitted or installed.

| Image | Key variants passing | Distinct masks (keys) | Tag variants passing | Distinct masks (tags) | Original exact |
|---|---:|---:|---:|---:|---|
| Mazda | 256 | 113 | 65536 | 17 | 128/128 |
| VW | 256 | 112 | 65536 | 17 | 128/128 |
| Toyota | 256 | 113 | 65536 | 17 | 128/128 |

Mazda and VW tests performed in JS on reconstructed source bytes. Initial Toyota JS test with a manually transcribed hex header failed due to the transcription; discarded that test and independently ran the entire exhaustive test with Python on the actual uploaded Toyota bytes, which passed. No original bytes changed.

Total 768 key variants, 196608 tag variants, 384 original header bytes reproduced. These experiments establish that the codec does not constrain the tag; they do not prove it is random, optional, or ignored by the bootloader. A real loader could enforce another independent rule. This is not a cryptographic authentication test.

For the original Mazda tag195 and key180, tag-key mod256 is15; VW tag214 and key20 gives194. No constant additive key/tag relation. Previous CRC screening remains inconclusive. Further repetitive codec roundtrip tests cannot resolve semantic loader checks. Next: inspect additional independently sourced original images, factory loader or programmer dump, and classify actual application/flash layout separately. No device operations, no modified firmware image generated, no MT8163 Tools changes.
