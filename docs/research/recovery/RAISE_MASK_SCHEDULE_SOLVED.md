# Raise UPG mask schedule recovered

The mask is the total Hamming weight of the normalized bytes in the current 64-byte block, reduced modulo 128. Normalize x=(23-encoded_byte)&255, then apply the existing bit permutation LUT[mask]. Hamming weight is invariant under permutations, so the encoder derives exactly the same mask from the decoded block. An edit that changes Hamming weight can change the permutation of the entire block; do not reuse its previous mask.

## Actual checks
- Mazda source reconstructed from Actions job 145308428072: 21916 bytes, 343 blocks. Fit seven individually unique anchors against affine functions modulo128 of block index, sum, XOR, normalized sum, normalized XOR, weighted sum, normalized popcount. Only popcount yielded an exact affine fit, coefficients a=1, b=0. Tested all 106 prior selected masks: 106/106 match. All 11 anchor groups include the predicted mask.
- VW source reconstructed from SAMPLE records in Actions run 47556849192: 95996 bytes, 1500 blocks. Predicted vector mask90, SP 0x200030D8, reset 0x0800295D. Independent startup literal at file 0x1D8 matches SP with predicted mask112. Repeated default vectors and startup instructions coherent.
- Toyota user upload RZC_IAP_B1_G_FT_RZ_64_0004.upg: 46344 bytes, 725 blocks, SHA256 4209c9e5a7d7531993443f917a93446871e1f5f0a310328d7dfdf87809523ad8. Actual local Python run predicts mask56 at 0x80 and mask63 at 0x140, consistent with prior independently anchored values. Vector SP 0x20001BC8 and reset 0x28D5. Repeated default handlers 0x28FF corroborate.
- Exact decode/encode roundtrips performed on all three complete files: Mazda and VW using whole_image_codec.mjs functions, Toyota using independent local Python implementation. Total 164256 bytes across 2568 blocks. Roundtrip alone is not proof of correct semantics: it is guaranteed by popcount invariance and invertibility. Independent code and vector anchors provide the substantive evidence.

## Limits
The application codec is now strongly established across all three samples. First 128 bytes are container metadata and their interpretation remains unresolved; applying the transform to them yields no established plaintext header. Preserve those bytes in future experimental images unless metadata format is known. End-of-image partial blocks roundtrip, but loader padding/validation behavior not proven. No checksum, signature, bootloader acceptance or recoverability established. No original firmware changed or flashed. The next task is complete application disassembly and offline metadata/checksum analysis, not hardware installation.

Implementation: firmware/whole_image_codec.mjs (commit 55bf213).
