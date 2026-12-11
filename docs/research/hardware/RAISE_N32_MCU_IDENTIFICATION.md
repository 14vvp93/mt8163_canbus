# Raise N32 peripheral-library fingerprints

Source MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072. File offsets throughout. Offline analysis; no firmware modifications. Prior RAISE_SPI_INITIALIZATION.md and RAISE_DISPLAY_SPI.md assumed STM32F1-like registers but explicitly left GPIO register offsets unresolved. The N32 SDK resolves this discrepancy.

## Independent disassembly

Locally ran clang ARMv7-M and llvm-objdump on selected bytes from blocks 0x4080 mask 60, 0x40C0 mask 86, 0x4100 mask 114, 0x4140 mask 41, 0x4440 mask 5, and 0x3D00 mask 116 (decimal masks).

At 0x40B2-0x40B8, r1=1 and r0=0x1005, BL 0x4444. At 0x4444 the function loads literal RCC base 0x40021000, reads [base+0x18], sets or clears the caller mask according to r1, writes it back, returns. N32 RCC_EnableAPB2PeriphClk matches: AFIO=1, GPIOA=4, SPI1=0x1000. Therefore this call enables all three peripherals.

0x3D00 sets structure halfword +0 to 0xFFFF, bytes +2,+3,+4 to 0, word +8 to 0, word +12 to 15. This matches N32 GPIO_InitStruct under short-enum layout: Pin, GPIO_Current (2mA), GPIO_Slew_Rate (High), GPIO_Pull (None), padding, GPIO_Mode (Input), GPIO_Alternate (NO_AF=15). The mode enum includes 32-bit interrupt/event flags, explaining the word alignment at +8.

0x3D16 STR r1,[r0,#0x18]; BX LR matches GPIO_SetBits (PBSC).
0x187C STR r1,[r0,#0x28]; BX LR (prior recovered block 0x1840 mask 64) matches GPIO_ResetBits (PBC).

Candidate 0x3B80 mask 126 has unique PUSH.W signature at 0x3BAC, followed by literal reference to EXTI base 0x40010400 at 0x3CFC (candidate 0x3CC0 mask 71), consistent with GPIO_InitPeripheral including interrupt/event configuration. Intermediate blocks unresolved. No central recovery-map promotion.

## GPIO interpretation

0x40A8 initialization calls 0x3BAC five times. The verified stack words at +8 and +12 are [2,0] for PA5 and PA7, [1,0] for PA6, PA4, PA2. Under matching N32 SDK these are GPIO_Mode_AF_PP (alternate function push-pull), GPIO_AF0 for PA5 and PA7, and GPIO_Mode_Out_PP (output push-pull) for the three other pins. PA2/PA4 are set high at 0x4118/0x4120 by 0x3D16. PA6 is an output rather than a configured SPI MISO alternate function in this routine. PA5 SCK and PA7 MOSI are probable under AF0 mapping, not physically verified. Thus prior full-duplex SPI peripheral configuration does not establish a wired full-duplex link. GPIO masks 0x04/0x10/0x40 in the transport are PA2/PA4/PA6, with high/low semantics now supported by N32 driver comparison; their external chip functions still unknown.

## MCU family evidence

Compared N32L43x, N32L40x and N32G43x SDK sources in RT-Thread repository under bsp/n32/n32gxx_lxx/libraries/{family}_Firmware_Library:
- CMSIS/device/{family lowercase}.h: GPIOA=0x40010800, EXTI=0x40010400, SPI1=0x40013000, CAN=0x40006400, RCC=0x40021000. GPIO PBSC=+0x18, PBC=+0x28.
- {family lowercase}_std_periph_driver/inc/{family lowercase}_gpio.h and src/{family lowercase}_gpio.c: structure, default values, output helpers and mode values above.
- corresponding rcc.h: exact enable masks 1/4/0x1000.
- corresponding rcc.c: RCC_GetClocksFreqValue starts with CFG_PLLMULFCT_MASK 0x083C0000, matching literal at firmware 0x454C and initial instructions at 0x4474. SDK calculates PLL, SYSCLK, HCLK, PCLK1/2 and ADC clocks. This is another independent fingerprint; full firmware implementation not yet recovered.

Reference directory: https://github.com/RT-Thread/rt-thread/tree/master/bsp/n32/n32gxx_lxx/libraries

N32G45x and ordinary STM32F1 have different GPIO register layouts. N32G430 specifically uses a different GPIO base; do not generalize from family naming. N32G43x SDK, N32L40x and N32L43x are compatible reference candidates, not exact silicon identification. Other N32 derivatives may share this library. Chip markings/ID or discriminating firmware evidence required.

## Next

Use matching SDK algorithms to constrain RCC 0x4480-0x4540 and GPIO 0x3BC0-0x3CC0 permutation candidates; trace actual startup clock configuration, and infer SCK only once PCLK2 is established. External SPI display chip remains unknown. No firmware flashing, live vehicle traffic or hardware test.
