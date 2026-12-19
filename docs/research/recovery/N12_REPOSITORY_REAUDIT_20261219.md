# Cross-repository re-audit — 2026-12-19

Scope: backup-first research for the user's Mazda 3 BK Raise RZ-MZD05. This is a first-pass source/document inventory, not a completed line-by-line audit or a new physical acquisition. No firmware, protection or device changes.

## Sources and ownership

- [mt8163_canbus](https://github.com/14vvp93/mt8163_canbus): main research repository. README, AGENTS, STATUS, ROADMAP and recovery reports reviewed. C offline models, Java host core, UART references, reverse tools. First-update object is relocatable, not an installation image.
- [mt8163_esp32](https://github.com/14vvp93/mt8163_esp32): README and tools directory reviewed. Passive TWAI 125/500 kbit/s capture, USB logger, signal explorer, stationary wizard; SWD tool directories exist but versions and source have not been audited in this pass. No hardware validation inferred from README.
- [public_worker pinned archive](https://github.com/14vvp93/public_worker/tree/8794b5ec1453aa452e69715e7d7fa41903d7782c/artifacts/AutoCan/research): directory inventory retrieved at pinned revision; default branch path returned 404. Historical evidence, not a development target. Contains CAN/UART/ADC/SPI/UPG/IAP/MCU and recovery audits.
- [Independent Mazda 6 repository, pinned revision](https://github.com/razziedazzel/mazda6-canbox-firmware/tree/17233a1e073b1f7e9e05caedfaeb0fd2ec31d441): README, HARDWARE.md, stock-backup README and directory inventory reviewed. Author reports N32G432 LQFP48, 128 KiB Flash, 32 KiB SRAM, 24 MHz crystal, DBG_ID 31244317, DPIDR 2BA01477, V0113 and IAP-RZ-00-0002-N12. Mazda 6 GH validation does not establish Mazda 3 BK compatibility.

## Backup evidence

Third-party author reports two identical full reads despite RDP1. This is a reported acquisition, not a new experiment on our unit. Do not infer actual target protection state or exact MCU from shared DPIDR alone. No new acquisition method implemented here.

Reference layout (exclusive ends):
- 08000000–08002800: 10240-byte IAP.
- 08002800–08007D1C: 21788-byte application.
- 08007D1C–08020000: 99044 bytes, reported all FF in prior pinned binary audit; not a general free-space guarantee.

Prior N12_STOCK_IAP_REVERSE.md records computed SHA256 of full reference 7bcba9bae9c3d0adfd806d4c6a104c510f9179e56b891ad8d7e08fcd4e92bc0a, exact app match to archived decoded UPG and exact slices. Hashes not recomputed in this pass. V0113 is not a substitute for the user's reported V0112.

## Interface comparison

Third-party GH hardware report: USART1 PA9/PA10 19200 8N1, CAN PA11/PA12 125 kbit/s, ADC PA3 channel 4 and PB1 channel 10. Our MT8163 updater observation 38400 concerns update transport; do not conflate runtime and update baud or GH/BK wiring. GH steering ladder and output assignments must not be copied to BK without evidence. Prior stock IAP audit reports selector 02 versus archived host selector 08, delayed handoff and final-write retry fallthrough; actual installed loader remains unverified.

## Completion criteria and outstanding audit

Primary user goal: genuine full target Flash backup. Preserve original hardware and protection state. Use supported acquisition/export routes; if unavailable, record the limitation. Two independent 131072-byte reads, matching SHA256, provenance, region validation and revision-aware comparison are required. Existing verify_backup.mjs is strict to archived V0113 and may reject a legitimate different revision; distinguish structural validation from exact reference equality. No restoration guarantee follows from matching files alone.

Outstanding: audit exact SWD tool versions and actual logs, source-level review of all four repositories, independent hash recomputation, current CI verification, revision-specific backup validation, physical target identity and authorized recovery. No new code tests or hardware operations performed in this documentation pass. Android work remains deferred.
