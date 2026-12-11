# N12 SPI nominal cadence and auxiliary initialization

Original archived FW_DUMP job 145308428072, 21916 bytes. Reconstructed the relevant decoded blocks with the normalized-byte popcount mask and bit permutation. Actual local clang ARMv7-M / llvm-objdump disassembly of 1100..113F, 4EE0..4F9F, 1CF8..1D7F and 4180..42BF. Full original digest was not recomputed in this pass. All code addresses are file offsets.

## Foreground call and timing

- 4EE4 loads the 200000EB event byte; 4EFA..4EFC derives 200000EA.
- 4F36 LDRB; 4F38 LSLS #28 tests bit3. 4F3E clears mask 8, 4F42 stores, 4F44 BL 1114.
- 1114 LDR literal 1124 = 200000EC; 1116 LDRB; 1118 LSLS #24 tests bit7. 111A BMI returns at 1120 when set. Otherwise 111C B.W 1CF8 invokes the SPI selector counter.
- TIM4 producer sets 200000EA bit3 at threshold 50 (see [scheduler audit](../protocol/RAISE_SCHEDULER_AND_QUEUE_AUDIT.md)). Normal clock configuration gives 1 ms tick (see [clock audit](../hardware/RAISE_CLOCK_CAN_TIMING_VERIFIED.md)). Thus nominal dispatch opportunity 50 ms, 11 events per full cycle = 550 ms, provided no inhibition or coalescing. Event flags are not queued counts; no measured deadline or catch-up bursts.

n12_spi_event takes a consumed event boolean and mode byte. Mode bit7 set pauses the selector phase (stock). Lost external qualification resets it (proposed policy). No MMIO or physical SPI operation.

## Auxiliary initial bytes

Re-ran recoverRam algorithm against raw archive blocks at 53C0..55BF: 1524 decompressed bytes, 433 compressed bytes consumed. The [scatter-load table](../recovery/RAISE_FLASH_LAYOUT_FULL_IMAGE.md) places this region at 20000000. First 20 bytes: 00 51 25 02 00 00 00 00 0C 06 02 00 00 00 00 00 00 00 00 00. Therefore 20000008..0A initial data = 0C 06 02, selector counter at 20000010..13 initial zero; 200000EC initial zero. Only aligned literal for 20000008 in the application scan is 1D70. Computed pointer accesses remain possible; this does not prove auxiliary data is constant at runtime. The new initial-aux constant is evidence, not an automatic substitute for a qualified live buffer.

## SPI clock estimate

Stock 40A8 configuration writes CR1=037F with reset-default preserved fields (see [SPI initialization](RAISE_SPI_INITIALIZATION.md)). BR=7 -> PCLK/256. Assuming matching N32 clock routing SPI1 on APB2 with the established normal 36 MHz PCLK2, SCK=140625 Hz, MSB first, 8-bit, mode3. 139 wire bytes per full 11-event cycle, ideal clock-only transfer time 1112/140625 = 7.91 ms total (excludes GPIO phases, busy loops and IRQ latency). Not measured; not enough evidence to convert delay arguments into microseconds.

## Independent display control correction

The pinned archive's [28F handler trace](RAISE_DISPLAY_TX_XREF.md) is authoritative for this correction. 2E64 LSLS #0x1A moves bit 31-26=5 to sign bit; 2E6E/2E74 set record+12h mask4 and +0Fh mask10h. With data at +0Bh, that is data[7].2 and data[4].4. 2E88 LSLS #0x19 tests bit 31-25=6; 2E8E/2E96 set data[7].4 and data[4].3. The prior migration reversed these and the tests duplicated the mistake. Restored correct expressions and fixed explicit one-hot tests: 20h -> (10h,04h), 40h -> (08h,10h) at bytes 4,7. INFO shares data[4].3 with host bit6, not bit5. No new physical meaning assigned.

Tests: 256 mode byte cases with/without event, inhibited phase preservation, qualification reset, literal auxiliary packet, existing scheduler/transport regressions and corrected 65536-case control oracle. No flashing, hardware changes or traffic.
