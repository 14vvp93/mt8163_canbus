# N12 offline consolidation checkpoint

Baseline b5b9d18, offline #109 (49011214134) passed. No physical observations. Target Cortex-M4 object BSS 1244 bytes, scheduler text 9502 bytes. Compared with #100: step frame 256 -> 112 B, ADC 128 -> 56 B, LCD event 288 -> 152 B, UART batch 144 -> 56 B. BSS 1232 -> 1244 B, text 9382 -> 9502 B. Separate objects and individual frames, not linked footprint or maximum stack.

Architecture: injected peripheral bus -> SPSC CAN/UART queues -> qualified lifecycle/recovery -> ordered stock CAN and key model -> UART batch and LCD CAN/SPI candidates. RX parsing is independent under TX backpressure; no command execution. Startup and shutdown stable-field checks, explicit reset boundary, neutral resync, bounded scheduler, optional timeout policies. CAN/SPI candidates are not physically transmitted. No deployable image.

Original evidence: SHA-pinned 21916-byte UPG, 21788-byte app, 15 CAN and 12 UART dispatch entries, startup/scatter, journal, application IAP transition. Byte classification and modeled handlers do not equal complete semantics. Actual loader absent. See N12_FULL_REVERSE_PLAN.md and N12_RECOVERY_DECISION.md.

Functional priorities: speed/RPM and other passive data availability on actual MS-CAN remain unverified; doors including trunk, outside temperature sign/scale, climate and LCD physical behavior, MODE/PREV/NEXT source and gesture mapping require independent evidence. Offline text/INFO overlays exist; not vehicle-verified. Do not claim all Mazda signals or working replacement adapter.

Remaining offline work: review archived handler/data traces against these functional priorities, prioritize reproducible raw capture decoding and evidence gaps over micro-optimization; no Android changes until requested. Physical blockers: exact MCU and electrical routing, safe backup and independently established recovery, actual timing, passive captures and separate authorization. No hardware operation performed.

New read-only bench record checker (tools/reverse/audit_bench.mjs) validates required evidence categories, reported verdicts, metadata and digest syntax. Blank record intentionally NOT_TESTED. It cannot authenticate captures, verify measurements, determine restoration or authorize writes; allReportedPass means self-reported completeness only. Synthetic regression integrated into offline CI; new CI pending.
