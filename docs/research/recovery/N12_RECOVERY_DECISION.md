# N12 recovery decision matrix

Baseline 99b7958, offline #93 passed (48958894282). Cross-review of archived DFP, PCB, storage, updater and header evidence; no new physical observations.

## Candidate narrowing

A 48-pin package and stock journal accesses covering [0801F000,08020000) favor 128 KiB parts over 64 KiB variants if these paths are functional on the photographed board. The archived DFP 128 KiB C-package candidates with CAN are G432CB, G435CB, L406CB and L436CB. L401CB lacks CAN in the archived SVD. This is a reference-pack shortlist, not an exhaustive silicon identification. The G430 SDK/DFP GPIO-base discrepancy remains unresolved and is not a decisive discriminator. All four listed candidates have sufficient documented SRAM for the observed initial stack 200026A8. No ranking among them without independent evidence.

## Address boundaries (exclusive end)

| Region | Start | End | Confidence |
|---|---|---|---|
| Pre-application window | 08000000 | 08002800 | Application offset verified; contents unknown |
| Original app | 08002800 | 08007D1C | Decoded original |
| Unobserved gap | 08007D1C | 0801F000 | Contents and write permissions unknown |
| Persistent journal | 0801F000 | 08020000 | Recovered software erase range |

0801F800 overlaps journal slot32; do not treat as independent boot partition. Application UPG is not a complete recovery image. No assumption that unused-looking gap is erased or safe.

## Recovery routes

| Route | Evidence | Blocker |
|---|---|---|
| Stock Raise IAP | Original updater selectors and original UPG codec | No general readback; loader acceptance/rollback unknown |
| Factory system-memory ISP | N32 documented GET_INF and CRC | Entry routing unknown; no arbitrary flash readback documented |
| SWD read-only | Candidate MCU families and five-pad header | Pad continuity, voltage, chip identification, protection unknown |
| Manufacturer factory image | No verified full image located | Exact board/revision and full original image needed |

Preferred first physical work is unpowered continuity and voltage qualification, followed by non-destructive identification/readback only if explicitly authorized. Stop at protection; no erase, option-byte changes, guessed header connections or trial writes. A complete backup would need independently verified repeated reads and region hashes, including loader and journal, not merely UPG reconstruction. Actual restoration remains unproven even with a dump. If safe recovery cannot be established, keep stock adapter and use host-side decoding.

Sources: hardware/RAISE_N32_DFP_AUDIT.md, hardware/RAISE_N32_MCU_IDENTIFICATION.md, hardware/RAISE_N12_PCB_PHOTO_AUDIT.md, hardware/RAISE_N32_FACTORY_ISP_AUDIT.md, recovery/RAISE_IAP_STATE_MACHINE.md, recovery/RAISE_HEADER_MASK_VERIFIED.md, recovery/N12_STORAGE_JOURNAL.md, recovery/RAISE_RECOVERY_GATE.md. No runtime changes. Next offline task: read-only validation of a future full backup against original application and storage evidence; never generate a flashable image.
