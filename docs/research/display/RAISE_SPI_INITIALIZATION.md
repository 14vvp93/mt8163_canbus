# Raise SPI1 initialization

Source MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072, SHA256 previously recorded as 263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074. All code addresses are file offsets. Offline static analysis. See RAISE_DISPLAY_SPI.md.

## Recovery evidence

Enumerated all 128 bit permutations per block using recover.mjs and matched stack structure stores, literal references, direct calls, register use and balanced returns. Candidate masks (decimal): 0x4080:60, 0x40C0:86, 0x4100:114, 0x4140:41, 0x45C0:46, 0x4600:31. Independently disassembled these selected bytes with clang ARMv7-M and llvm-objdump. No global recovery map promotion.

## Initialization at 0x40A8

Push r4-r7,lr; allocate 36 stack bytes; call 0x3D00 with SP. At 0x40B4 r0=0x1005, r1=1, call 0x4444. Its exact clock enable semantics remain unverified. Literal 0x4168=0x40010800, 0x416C=0x40013000.

Calls to 0x3BAC at 0x40D0,0x40DE,0x40F0,0x4100,0x4110 use GPIOA and stack structures with first halfword masks 0x20,0x80,0x40,0x10,0x04 respectively. Word at SP+8=2 for first two and 1 for remaining three; SP+12=0. Calls at 0x4118/0x4120 pass masks 0x10/0x04 to 0x3D16. GPIO helper register semantics and electrical roles still unverified; GPIOA PA5/PA7 are candidates for SPI clock/data on STM32F1-compatible mapping, not confirmed physical pins.

At 0x4124–0x4150 the nine halfwords at SP+0x10 through SP+0x20 are [0x0000,0x0104,0x0000,0x0002,0x0001,0x0200,0x0038,0x0000,0x0007]. Call 0x45F8 at 0x4158 with SPI1 base and structure pointer; then 0x45CE with r1=1 at 0x4160. Balanced return at 0x4166.

## Register writes

0x45F8–0x462E reads CR1, preserves bits masked by 0x3040, ORs the first eight halfwords and writes the result at peripheral+0. Clears bit 0x0800 at peripheral+0x1C, then writes ninth halfword 7 at peripheral+0x10. 0x45CE sets or clears CR1 bit 0x40 based on its second argument. With reset-default preserved bits, CR1=0x033F before enabling, 0x037F afterward. Other preserved bits cannot be assumed zero if initialized again.

Under STM32F1-compatible SPI register interpretation (ST HAL definitions: https://github.com/STMicroelectronics/stm32f1xx-hal-driver/blob/master/Inc/stm32f1xx_hal_spi.h): master, 8-bit, MSB first, full duplex, CPOL=1, CPHA=1 (mode 3), software NSS with SSI high, BR=7 (PCLK/256). Exact PCLK and measured SCK unknown; 24 MHz PCLK would imply 93.75 kHz, 48 MHz would imply 187.5 kHz. CRC polynomial register=7; CRC enable bit is preserved, so do not assume CRC state outside reset initialization. The +0x1C bit clear is consistent with SPI rather than I2S selection.

## Next

Trace RCC clock tree and 0x4444, GPIO configuration helper 0x3BAC and selector scheduler; identify external display controller only with supporting evidence. No hardware validation, firmware modification, flashing or vehicle traffic.
