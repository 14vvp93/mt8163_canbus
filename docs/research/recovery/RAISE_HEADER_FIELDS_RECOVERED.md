# Raise UPG header fields recovered

## Method
Searched the decoded Mazda and VW images byte-by-byte for a 64-byte window with the same equality pattern as the second header block. A unique exact match in each was at file offset 0x18A0 (mapped flash address 0x08004020 on those images). Both decoded windows are identical: ASCII VWNZ000-XP38400-VW00001-Cust000-Prt0000-171111a-V001111, NUL, seven FF bytes, NUL. The actual uploaded Toyota image was separately decoded locally and contains exactly the same 64-byte template at 0x18A0.

For each image, test all 128 existing LUT permutations and derive key=LUT[mask][(23-raw[0x77])&255] from the known NUL at 0x77. Header byte decoding is (LUT[mask][(23-rawByte)&255]-key)&255. One mask/key pair matches all 64 known bytes per image. Apply the same transform to raw offsets 0x20..0x29 only; the other first-block bytes are 0x17 padding, not subject to that transform.

## Confirmed fields
| Image | Mask | Key | Decoded 10 bytes | Payload length | Payload byte sum | Unknown tag |
|---|---:|---:|---|---:|---:|---:|
| Mazda | 39 | 180 | 0000551c00202e0700c3 | 21788 | 2108935 | 195 |
| VW | 79 | 20 | 0001767c00962c2400d6 | 95868 | 9841700 | 214 |
| Toyota | 113 | 32 | 0000b488003db55b00e6 | 46216 | 4044123 | 230 |

0x20..23: unsigned big-endian length, exactly original file length minus 128.
0x24..27: unsigned big-endian additive sum of the fully decoded payload bytes [0x80:end], modulo 2^32.
0x28..29: unsigned big-endian unknown tag. Not yet established as another checksum, seed, random field, or something else.

Length and sum independently computed from full Mazda and VW source bytes reconstructed from Actions logs, and full Toyota uploaded file (SHA256 4209c9e5a7d7531993443f917a93446871e1f5f0a310328d7dfdf87809523ad8) locally using Python. Exact matches in all three. Read-only JS inspector firmware/inspect_header.mjs tested on Mazda and VW; Toyota independently checked with Python. These findings supersede the earlier direct CRC search, which could not identify the transformed metadata.

## Limits
The header transform is established for these three images using a known template. How the loader obtains its mask/key without the plaintext template and the meaning of the final two bytes are unresolved. No claim that the additive sum is the only loader integrity check. No modified firmware generated or flashed, no device operations. Next: investigate remaining tag and relationship between header parameters, then offline validation of any proposed metadata construction.
