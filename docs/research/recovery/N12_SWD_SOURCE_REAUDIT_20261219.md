# SWD source re-audit — 2026-12-19

Reviewed mt8163_esp32 default-branch tools/swd_diag README, src/main.cpp, src/swd.h and src/diagnostic.h, plus tools/swd_probe README. Source inspection is targeted, not a full line-by-line verification.

- README describes V2–V4, but current main.cpp prints V10. Historical V9 is not necessarily current HEAD. Pin exact artifact and commit before interpreting logs.
- CMSIS-DAP bridge and independent serial diagnostic are separate ESP firmware projects.
- Diagnostic checks parity, bounds WAIT retries to 16, rejects invalid ACK and unsupported overrun mode, checks AHB MEM-AP and DeviceEn, and stops on unexpected errors. Both pins return to input mode. Debug-port sticky clear is not flash protection removal.
- Current diagnostic includes peripheral clock configuration in addition to reads; do not characterize every command as strictly read-only. No new hardware commands executed in this audit.
- Existing probe README hypothesizes pad 1 VDD and pad 5 NRST; pinned third-party HARDWARE.md reports pad 1 NRST and square pad 5 3V3. Pads 2 SWDIO, 3 GND, 4 SWCLK agree. Actual board continuity and voltage must determine the target mapping; keep disputed pads disconnected.
- Test directory contains test_diag.cpp and test_swd.cpp. Tests were not executed in this pass.
- Backup remains unqualified: no new target dump, no independently verified V9 logs in this pass, no protection changes or flash operations. Existing third-party dump does not substitute for target backup.
