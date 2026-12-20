# V0113 package 8 checkpoint

2026-12-20. Existing evidence consolidated; no new hardware access.

## Memory geometry

The archived [Nationstech DFP audit](../hardware/RAISE_N32_DFP_AUDIT.md) records N32G432CB with 128 KiB Flash and 32 KiB SRAM, and C8 with 24 KiB SRAM. Candidate SRAM [0x20003000,0x20003800) fits both variants. This establishes documented geometry, not physical ownership. Owner backup DBG_ID 0x31244317 and 128 KiB acquisition are documented in [backup evidence](N12_OWNER_V0112_BACKUP.md).

Stock initial MSP and scatter end: 0x200026A8. Candidate starts 2392 bytes above that boundary. Raw halfword-aligned reference scan reported no hits; computed addresses, DMA and runtime ownership remain unqualified. Integration CI 50651700976 passed.

Resource-only build 50650151830: 5220 bytes text, 220 bytes BSS; reservations 6144 and 2048 bytes, leaving 924 and 1828 bytes respectively. Selected C frame sums from CI 50650492431: CAN observer 64, UART report 144, key callback 40, key TX 40 bytes. These are not worst-case stack bounds; assembly, stock callees, compiler differences and nested exceptions remain excluded.

## Next gate

Do not repeat MCU identification or raw reference scans. Before any experimental update, qualify owner V0112 recovery on bench, verify SRAM ownership and stack/timing, and confirm stock loader transport acceptance. Keep autonomous INFO and UART activation gates disabled until qualified. No flashable image approved. Termux diagnostics deferred by owner.
