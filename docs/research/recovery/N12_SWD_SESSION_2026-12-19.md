# Raise SWD recovery checkpoint — 2026-12-19

Target: existing RZ-MZD05 / Pocket Link N12. Main research repository: mt8163_canbus; ESP32-S3 probe implementation: mt8163_esp32; public_worker is archival only.

## Prior session evidence

Reported DPIDR 0x2BA01477, AP0_IDR 0x24770011, AP0_BASE 0xE00FF003, CPUID 0x410FC241, CTRL_STAT_POWER 0xF0000000; direct Flash read at 0x08000000 returned FAULT. Prior session identified N32G432CB candidate, RDP1 active, RDP2 inactive, 128 KiB Flash, 32 KiB SRAM, application at 0x08002800 and installed V0112. These are historical session findings, not fresh measurements. V0113 UPG is not a complete installed-device backup.

Probe wiring reported: GPIO8 SWDIO, GPIO10 SWCLK, common GND, separate Raise power. User confirmed COM8 connection. Probe source checkpoint: https://github.com/14vvp93/mt8163_esp32/commit/5ac59788f9ea880411ca8377af19611629b096a6 . Source diagnostic.h already implements option-status, SRAM survey, hardware and DMA status reads. Latest commit adds a restricted DMA clock write primitive; its presence does not establish hardware validation or installed probe version.

## Next session

Establish installed probe command set and version, preserve original transcripts, verify read-only identification and compare existing SRAM evidence. Do not repeat completed tests without a specific discrepancy. No protection changes, erase, target writes or firmware update during this checkpoint. Document each subsequent experiment, exact command, output, interpretation and commit/CI status in GitHub. No new physical measurements or Flash dump were obtained in this session.
