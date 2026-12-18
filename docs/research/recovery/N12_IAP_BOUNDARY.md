# IAP application boundary cross-check

Baseline 61073f9, offline #95 passed. Re-decoded archived 21916-byte original in an independent JS pass, inspected literal values and cross-checked archived instruction listings and candidate control-flow inventory. Added a SHA-gated regression using repository decoder and inventory. No device traffic.

## Application-side evidence

- 0F98 literal 0801F800, 0F9C E000ED08, 0FA0 05FA0004. At 0F58 call 38A8, branch on result 1 to non-returning loop; otherwise call 3B44, 3A58, 3A48 and request system reset. The archived listing shows 3B44 unlock-key writes to FLASH+4, 3A58 aligned word-program candidate, and 3A48 lock bit. The 38A8 literal is RCC base 40021000, so do not label this helper a flash-protection check. The reset path does not inspect the word-program return status before reset.
- 3D54 literal 08002800, 3D58 E000ED08, 3D5C 0801F800. Startup caller 4FF2. At 3D1C the application sets VTOR to its own vector base, reads the journal-overlapping location, and compares the saved word with 6 before a conditional erase-helper path. The reset path instead supplies 61h to the program helper. They are different values; no bootloader state-machine inference follows. The conditional erase helper and shared journal page make actual persistence/rollback behavior a blocker.
- 53B4 decoded word 87h corroborates app version response selector. Archived service audit identifies IAP version candidate read at 08001000 through helper 45BC, outside original application. No loader bytes available.
- Candidate inventory edges 361A and 5332 enter 0F58; 4FF2 calls 3D1C. These establish application call sites, not actual bootloader acceptance.

## Conclusion

The application requests a reset and performs a marker-related flash operation, but subsequent loader entry and package acceptance cannot be verified from the app alone. Do not invoke the reset path on hardware or infer a rollback guarantee. Keep original IAP host, factory ISP, and SWD as distinct routes. Next: static read-only IAP reply/metadata analysis or physical qualification when available. Sources: N12_PROTOCOL_LISTING_RUN7.txt, N12_STORAGE_LISTING_RUN10.txt, RAISE_SERVICE_COMMANDS.md, RAISE_IAP_STATE_MACHINE.md and original archived fixture. New CI pending.

**Later evidence:** [Stock IAP reverse audit](N12_STOCK_IAP_REVERSE.md) supersedes the missing-loader/TAG assumption for the exact pinned third-party loader; actual installed-device compatibility and recovery remain unverified.
