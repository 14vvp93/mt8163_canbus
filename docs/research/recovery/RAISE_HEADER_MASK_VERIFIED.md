# Header mask generation verified

For each original UPG, normalize the first 128 raw bytes with (23-b)&255. The header mask is the total population count modulo 128, over both 64-byte blocks together. No search or identity-template matching is needed for the mask. The key is recoverable from the known NUL at raw offset 0x77 via LUT[mask][normalized[0x77]]. The ten metadata bytes at 0x20..29 and the identity at 0x40..7F use the same mask and additive key. Other bytes in the first block are literal 0x17 padding.

| Image | First 64 popcount | Second 64 popcount | Total | Mask | Key | Tag |
|---|---:|---:|---:|---:|---:|---:|
| Mazda | 41 | 254 | 295 | 39 | 180 | 195 |
| VW | 27 | 180 | 207 | 79 | 20 | 214 |
| Toyota | 29 | 212 | 241 | 113 | 32 | 230 |

Actual Mazda and VW bytes retrieved from existing Actions logs, and Toyota from the uploaded file in the working container. Verified exact reconstruction of all 128 original header bytes per image (384/384 total), and length and additive decoded-payload checksum. JS read-only verifier tested on Mazda/VW; independent Python verification on Toyota. The inverse header transform is the inverse LUT applied to (plaintext+key)&255, then subtraction from 23 modulo 256.

Independent template-free cross-check: derive candidate additive key for each of the 128 masks from the known high byte of the actual payload length, check the four-byte big-endian length and decoded payload sum. Length alone leaves masks 7 and 39 on Mazda, 79 on VW, and 113 and 115 on Toyota. Length and sum together leave exactly masks 39,79,113 respectively and the same keys as above. This is an offline method using file length and payload checksum; actual loader implementation is not known.

## Remaining tag

The 16-bit field at offset 0x28 (195/214/230) remains unidentified. Tested byte sum, XOR, population count, weighted byte sum, Fletcher16, CRC8 polynomial 07, MAXIM, SAE J1850, CRC16 CCITT-FALSE, ARC, XMODEM, MODBUS on several ranges (first eight decoded metadata bytes, identity, concatenations in both orders, raw/decoded/normalized payload, raw identity block, raw first eight metadata bytes). Compared full value, low/high byte, low-byte negation and complement. Mazda and VW have only unrelated isolated hits, no common rule. This finite search is not proof that the tag is random or unimportant.

No modified image or firmware output generated, no device operation. Exact original reconstruction confirms transform invertibility, not acceptance of edited images by bootloader. The new read-only verify_header.mjs (3da1547) does not create files or modify inputs. Next investigation: tag derivation and additional independent samples.

**Later evidence:** [Stock IAP reverse audit](N12_STOCK_IAP_REVERSE.md) supersedes the missing-loader/TAG assumption for the exact pinned third-party loader; actual installed-device compatibility and recovery remain unverified.
