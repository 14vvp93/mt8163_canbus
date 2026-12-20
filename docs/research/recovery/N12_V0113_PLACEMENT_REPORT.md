# V0113 package 4: concrete dry-run memory layout

Baseline b8e728b, offline CI [50622720334](https://github.com/14vvp93/mt8163_canbus/actions/runs/50622720334) passed. Build the existing ARM REL package and parse all nonempty SHF_ALLOC sections of its actual ELF32 little-endian ARM section table. Account for alignment, read-only code/constants/unwind sections, writable initialized load bytes and NOBITS RAM. Reject invalid layout, executable+writable sections and span overflow. Report exact section locations and unresolved symbols, check Thumb branch numerical reach from the existing CAN and TIM4 call sites; no instruction relocation or linker veneer is generated.

Use the exact pinned third-party [V0113 full backup](https://github.com/razziedazzel/mazda6-canbox-firmware/tree/17233a1e073b1f7e9e05caedfaeb0fd2ec31d441/stock-backup), verify full/app/loader SHA256 against [owner comparison](N12_OWNER_V0112_BACKUP.md). Download temporary reference in Actions only; never include it in the artifact. The owner V0112 ZIP remains private/unmodified.

## Provisional layout

- Flash: start 08008000 (next whole page after stock app exclusive end 08007D1C), end limit 0801F000 (conservative exclusion of persistent tail and marker). Require all bytes used in this dry-run plan to be FF in exact reference. Count whole FF pages and report aligned word references in stock loader/application.
- RAM: hypothetical start 20004000, limit 20008000 (candidate N32G432CB pack size). Leave stack/scatter below 200026A8 unchanged. Report aligned word references in stock loader/application, not a proof of absence of computed access. No physical RAM capacity certification.
- No new initialized data copy or zero-init entry is installed. Real startup integration, actual relocation, linker padding/veneers, indirect references, physical stack/IRQ margin, loader acceptance and restore remain open. Numerical fit alone is not allocation permission.

CI self-tests section alignment, load bytes, span overflow, illegal flags and branch ranges, then outputs V0113_PLACEMENT.json from the real object/full reference. Only REL objects and reports are artifacts; no executable, BIN or UPG. Later use the exact report to focus placement qualification, not revisit the whole firmware map.

## Measured first pass and dependency closure

[CI 50623186968](https://github.com/14vvp93/mt8163_canbus/actions/runs/50623186968) passed: Flash 3320 B, RAM 142 B; 46 FF pages in reference candidate interval. No aligned raw word references to selected Flash span, one to selected RAM span; report exact offsets and alternate hypothetical RAM ranges in next pass. The raw word does not establish access semantics. Do not approve any alternative automatically.

The actual partial link exposed two compiler ABI zeroing functions (__aeabi_memclr and __aeabi_memclr4). Supply tiny freestanding byte-clear implementations and test bounds for aligned/unaligned destinations. Require only the two intentional original stock symbols unresolved after the partial link; no guessed addresses for vendor library routines. Recompute section map after this change.
