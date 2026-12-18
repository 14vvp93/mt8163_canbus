# N12 stock IAP: header, state and recovery audit

Baseline `544b8273440169daa4d88d2f0d837e0d52b5cab9`. All 9 runs returned for the six latest commits plus `50c4d15` succeeded. This supersedes the unanswered TAG/loader questions in RAISE_HEADER_MASK_VERIFIED, N12_UPG_METADATA and N12_IAP_BOUNDARY **for the pinned third-party dump only**. It is not a qualification of our physical Pocket Link unit.

## Provenance and reference equality

Acquired the three binary files, SHA256SUMS and register snapshot from [stock-backup at 17233a1](https://github.com/razziedazzel/mazda6-canbox-firmware/tree/17233a1e073b1f7e9e05caedfaeb0fd2ec31d441/stock-backup). All three computed hashes match that manifest:

| File | Bytes | SHA256 |
| --- | ---: | --- |
| IAP bootloader | 10240 | 8857c668574ec68f1119850e5e3514eb5727a54f7f114fb7793fa81abf52dd50 |
| V0113 application | 21788 | 3d6d2f68e81bf8030ec029109cd9898067788e464104fdc34c8c4ca9ca8b0101 |
| Full Flash | 131072 | 7bcba9bae9c3d0adfd806d4c6a104c510f9179e56b891ad8d7e08fcd4e92bc0a |

The full image contains exact IAP and application slices at offsets 0 and 0x2800. The remaining 99044 bytes are all FF, including word 0x0801F800; this is one snapshot, not proof of unused physical memory. Independently decoded archived Mazda UPG SHA256 263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074: all 21788 application bytes match the independent application exactly. Reset vector is 0x0800015D and initial MSP 0x20001B68. IAP version at 0x1000 is length 19 followed by IAP-RZ-00-0002-N12 and NUL. The author's register snapshot identifies N32G432, DBG_ID 0x31244317, VTOR 0x08002800. Physical unit identity and installed loader hash remain unverified.

No third-party executable files are added to this repository. Original files were read locally, not executed, transmitted or modified.

## Actual loader instructions (base 0x08000000)

All instruction offsets below are relative to the loader base, unlike archived application-file offsets. LLVM 19 Thumb/Cortex-M4 disassembler was used; address ranges were reviewed at function entries and branch targets. Linear output alone is not code reachability. The header, transfer, erase, program, startup and response paths are classified below; the entire IAP is not semantically closed.

### Header integrity: previous TAG ambiguity resolved

- 0C90..0D30: byte normalization (23 minus input, modulo 256), population-count table at 2314 and bit permutation selected by accumulated count; table matches all 256 popcounts. Header invocation 1D7A..1D80 passes length 128, not two separate blocks. Payload invocation 2090..2098 passes actual chunk length.
- 1D88..1DA2 sums **all 128 transformed bytes** in an 8-bit accumulator. It compares byte 0x29 to the sum with that byte subtracted, modulo 256. On mismatch branches to failure path before identity decode.
- 1DB0..1DC2 subtracts transformed byte 0x28 from every byte of the second 64-byte block. Thus 0x28 is the additive key; 0x29 is a header check byte in the transformed representation, not part of a 16-bit cryptographic signature. The earlier decoded `tag` field is a legacy representation (key-subtracted bytes 0x28..29), not an independent required constant.
- 1DC4..1E0C compares the unmasked identity bytes to fixed Flash metadata at 0x08001020. The compare mask is bitwise OR of the package's eight identity-map bytes at identity+56 and the loader's corresponding bytes at 0x08001058, using bit 7 first. Error 5 is emitted for a mismatch. Do not assume identity text alone is the full check.
- 1E0E..1E58 extracts big-endian 32-bit length and payload additive checksum after subtracting the key from metadata bytes 0x20..27.
- Archived Mazda: population count 295, effective permutation 39, key 180, transformed check byte 119, sum of all transformed bytes modulo 256 = 238; removing the check byte gives 119 exactly. Historical decoded TAG 195 is (119-180) modulo 256. Both identities are equal on all 64 bytes; **56 required comparisons, zero mismatches**. Length 21788 and sum 2108935 independently match decoded payload.
- This shows additive integrity and identity checks, not cryptographic authentication in this inspected path. No claim about every other path or a different installed loader.

### Transfer and Flash boundaries

| Offset(s) | Instruction-grounded finding |
| --- | --- |
| 03AC..0458 | USART1 configuration helper receives numeric baud 38400 (0420), consistent with XP38400 metadata. Physical route/framing not measured. |
| 1920..1984 | Request builder uses maximum 64 data bytes, three file offset bytes, and selector **02** at 1936/1940 or 1966. Frame helper 05A4 copies the payload unchanged and emits frame command 69h. |
| 202C..2068 | Response payload length must exceed 4; three-byte file offset must equal expected offset at state+44. Header accumulation ends at 128 bytes. |
| 1800..181C | State 5 unlocks, calls erase helper for 0x0801F800, programs marker 6, locks, initializes erase cursor to 0x08002800. |
| 1C16..1C44 | State 5 iterates erase helper at cursor while cursor < 0x0801F800, advances cursor by 1024; does not check erase helper return at this call site. This is an address step, not proof of physical erase-page geometry. It finishes by setting state 6. |
| 207C..20BA | Decodes received chunk, adds bytes into running sum and increments received length, then calls write/readback helper path. |
| 171C..1786 | Rejects length not divisible by 4, assembles little-endian words, programs, reads each word back and returns 0 on mismatch. 1CC4 calls it up to five times. |
| 20BE..20E2 | After the intermediate-success return, advances file and destination counters; compares destination offset against 118784 (0x1D000 = 116 KiB); emits error 14 on exceeding bound. **The check follows the programming attempt**, so it is not a proven pre-write range guard. |
| 1CE0..1D10 | Final path compares accumulated length and sum with header, dispatches event 16, sends 85h completion. |

Nominal application region [0x08002800, 0x0801F800), 118784 bytes. This is the exact numeric bound in code, **not permission to extend or install a larger image**.

Important correctness concern: 1CD2..1CE0 retries the word-program/readback helper five times, then falls through to the length/sum comparison even if all retries returned zero. The final equality checks compare the *received decoded data*, not a fresh whole-Flash checksum. Hence the final block may have a path reporting success despite failed verification; this is a static control-flow finding, not an observed hardware failure. Investigate status/failure propagation further. Also check state transitions and watchdog timing before treating any failure as safely recoverable.

### Protocol incompatibility requiring resolution

The pinned loader's actual block request selector is **0x02**, while the archived AutoCanUpgrade DEX audit (RAISE_IAP_STATE_MACHINE.md and RAISE_UPDATER_TRANSFER_LIMITS.md) dispatches block request on **0x08**. The direct frame builder 05A4..05EA copies bytes unchanged. This is not a baud mismatch or numeric display issue. It is concrete evidence that matching application bytes do not by themselves establish host-to-IAP protocol compatibility. The installed bootloader may differ; other host/updater variants may handle 02. Do not attempt to bridge or test with live commands before observing the actual passive exchange.

### Startup, completion and recovery

- 2240..2276: reads word 0x0801F800; values 6 and 0x61 branch around the initial application handoff. Other values take a path that checks the application first word for erased value and can call the jump helper. Thus application reset marker 0x61 and loader update marker 6 have a concrete relationship.
- 0D44..0D60: jump helper checks (first word & 0x2FFE0000) == 0x20000000, loads reset vector and MSP and branches. The inspected helper does not verify a complete application checksum or check that reset vector is within application.
- 1EA8..1ECA: state 10/event 10 completion clears the marker by programming zero, disables IRQs and hands off to application. This is a single-image state marker, not an A/B rollback copy.
- Full dump is all FF after application, so the snapshot has no retained fallback image. State 5 erases the application region before writing the new payload; an interruption may leave no executable application. Marker 6 can direct startup away from app, but actual recovery depends on an intact IAP and compatible host, communication and power. A marker word alone does not qualify recovery.
- 06B0..06F8 includes a separate countdown-triggered handoff path. Further review must prove its interaction with marker, timers and failure/retry states. Do not label this loader universally interruption-safe.

## Reproducible read-only checks

`node tools/reverse/test_inspect_stock_iap.mjs` uses the repo's pinned original UPG and the independently observed metadata (no executable dump required for CI), compares all 32768 mask/value cases with the existing codec and checks checksum corruption, identity bitmap OR, length, sum and independently known application hash. `node tools/reverse/inspect_stock_iap.mjs loader.bin application.bin full.bin` requires all three exact SHA-pinned third-party originals, validates the full partition equality and popcount table and reports JSON. Both passed locally against the original bytes. The scripts have no device I/O, write path, image exporter or installation approval. This is analysis/verification, not an IAP emulator or a proof of device acceptance.

## Gate and next work

Recovery gate remains CLOSED. Next offline work: classify remaining request/response state transitions (especially selector 02 versus Android host 08), failure propagation and reset/watchdog paths with exact targets, then obtain passive actual-unit version and traffic and qualify non-destructive backup/restore independently. Do not build flashable images, probe with a live updater, remove protection, perform erase or change production MT8163 Tools. No hardware operation was performed.

## Follow-up control flow

See [N12 IAP control-flow audit](N12_IAP_CONTROL_FLOW.md) for verified dispatcher coverage and two critical conditional failure paths. The startup marker only gates the immediate handoff; delayed countdown performs no marker recheck. Exhausted program/readback attempts converge on the same received-counter checks as success. The bound comparison is after intermediate programming and is skipped on final return 2. These findings do not qualify physical recovery.
