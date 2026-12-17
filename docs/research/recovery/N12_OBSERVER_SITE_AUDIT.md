# N12 first-update observer placement and dispatch boundary

Baseline 3776c5e; offline #154 (50162401129) and public replay (50162401177) passed. This is the stock-preserving first-update investigation, not a replacement HAL or an installation image.

## Exact original boundary

The SHA-pinned original fixture is decoded with the existing codec; the initialized RAM table is independently recovered with the existing decoder. The new audit checks the complete instruction bytes of the dispatcher 52C..55B and consumer 560..5AD, table-base literal at 55C, and static call edges:
- 4F90 -> 560, one discovered direct caller of the consumer;
- 5A6 -> 52C, one discovered direct caller of the dispatcher;
- no discovered direct branch target or PC-relative literal overlapping 5A6..5A9. Indirect and unmodeled references are not excluded.
- Call at flash 08002D26, return 08002D2A; 20-byte RX record, 32-byte stock consumer frame. Prior unlinked wrapper text/literal size 24 bytes and prior additional deepest static stack estimate 48 bytes remain estimates, not newly compiled measurements.

Dispatcher selects full 32-bit standard or extended field on IDE byte zero/nonzero, iterates eight-byte RAM entries at 20000574, and stops only at the zero-ID/zero-function pair 200005EC. Fifteen original table entries confirmed. Matching callback receives record+11 and raw DLC, via tail BX after restoring R4/R5. Neither RTR nor maximum DLC is checked in this routine. The consumer zero-fills bytes beyond DLC when DLC<8, and passes its record pointer. These are stock observations, not a recommendation to accept invalid records in new code. Dispatcher overwrites its own working flags before meaningful conditional control; wrapper still needs an ABI audit at actual linked placement.

The narrow instruction-specific dispatch-boundary model executes the pinned path to the callback boundary, not ARM machine execution or the callback. 131072 combinations of all 11-bit IDs, standard/extended selector, RTR and DLC 0..15 independently checked against original known callbacks. Extended IDs with upper bits set are not truncated; record is untouched. The C passive regression now tests the same 131072 flag/DLC/ID combinations (plus existing 18432 stock candidate model cases): reject extended, RTR, unsupported IDs and wrong exact DLC, and do not change the original input or publish rejected data.

## Placement result

The audit scans the entire original code interval [1C8,53C8) for runs of uniform 00/FF >=4 bytes; each run is annotated if overlapping known data or discovered literal accesses. Maximum run 17 bytes at 18EF..1900, within identity data, no run even 24 bytes. This scan does not prove all nonuniform code required or exclude all possible rewrites. Previously reviewed residual fragments are not free space. No safe in-image insertion location has been established. Do not collect scattered padding, overwrite data, reclaim dead-looking code, or expand image solely on an address-space estimate. 

Scatter zero-init ends exactly at original SP 200026A8. This is not physical SRAM capacity and supplies no qualified location for observer state or extra stack. The prior flash gap above 08007D1C remains unqualified. No verified allocation for wrapper, observer, age/storage or queue hook. The report explicitly approves zero flash and RAM ranges.

## Data route and next stage

Existing passive nine-slot observer intersects stock dispatch at 285, 2A0, 400, 433. 201, 420, 265, 460, 295 are absent from those stock entries; 43E is present in stock and separately observed by the independent body-source helper. Exact signal calibration and appearance on the actual car's connected CAN bus remain unresolved. Preserve all original callback behavior and original RX record contents; an added observer must not change whether the stock dispatcher is invoked. No new UART command: the previously documented ambiguous FD route is still unresolved. A genuine first update needs qualified flash/RAM placement and loader/restore evidence, followed by a compatible bounded reporting route. Do not generate a modified UPG before then.

Validation: local Node audit, boundary test and original comparison pass; C dispatch regression passes under GCC warnings-as-errors and UBSan. CI adds the new audit regression; whole regression pending. No hardware transmission, device operation, executable patch or flashable image.
