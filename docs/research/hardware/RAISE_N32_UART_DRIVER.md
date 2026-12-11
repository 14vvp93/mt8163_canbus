# Raise USART1 startup configuration and N32 driver mapping

Source MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072; SHA256 263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074 as previously recorded. All code addresses are file offsets. Offline static analysis only.

## Startup baud rate

Re-executed recover.mjs from the research branch against the complete FW_DUMP and decompressed 1524-byte initialized RAM image. At RAM 0x20000506 the bytes are 00 4B (little endian 19200).
- 0x5014 BL 0xF24 (existing mask 13 at 0x5000).
- 0xF24 LDR r0,[PC,#4], literal 0xF2C=0x20000506.
- 0xF26 LDRH r0,[r0].
- 0xF28 B.W 0xBD4 (existing mask 64 at 0xF00).

Thus startup passes the initialized baud-rate halfword directly to the USART1 configuration function. A separate all-permutation literal scan also finds candidate references at 0xCE8 and 0x1850; their semantics and possible runtime changes remain unverified. 19200 is the static initial setting, not a measured line rate.

## Newly reconstructed initialization

Used repository permutation algorithm and independently disassembled selected bytes using clang ARMv7-M / llvm-objdump. New local masks: 0xC00=62, 0xC40=60, 0x4C80=36, 0x4D80=41 (decimal). Existing masks 0xBC0=53 and 0xC80=48. No global map promotion.

0xBD4 preserves input baud in r9.
0xBE4 sets NVIC channel candidate 0x25 (decimal 37) in a four-byte structure and calls 0x42AC. NVIC helper semantics still require independent confirmation.
0xC04 and 0xC0C call 0x4444 with masks 4 and 0x4000 respectively: GPIOA and USART1 APB2 clock enables under N32 SDK.
0xC12 calls 0x3D00 (GPIO_InitStruct).
0xC1A stores GPIO mode=2, alternate=4, then pin mask 0x200 (PA9) and calls 0x3BAC with GPIOA.
0xC30 stores pin mask 0x400 (PA10), sets pull byte +4 to 1 (pull-up), retains mode/alternate, calls 0x3BAC.
0xC46 calls 0x4DCC (USART_StructInit candidate).
0xC4A–0xC62 builds USART_InitType at SP+0x10: baud from r9, word length=0, stop bits=0, parity=0, mode=0xC, hardware flow control=0. 0xC6A calls 0x4D1C with USART1 base 0x40013800 and the structure pointer.
0xC76 calls 0x4C8A with 0x0525 and enable=1. N32 USART_INT_RXDNE=0x0525; disassembly of 0x4C8A shows register selector bits 5..7 and mask 1 shifted by bits 0..4, matching USART_ConfigInt exactly.
0xC7E calls 0x4CBA with enable=1 (USART_Enable candidate, prefix confirmed). Complete following block not recovered.

Conclusion: USART1, initial 19200 baud, 8 data bits, no parity, 1 stop bit, TX/RX, no RTS/CTS, RX-not-empty interrupt enabled. PA9/PA10 AF4 configured; TX/RX roles inferred from matching peripheral pin mapping and conventional assignment, not physical board tracing. Logic voltage and connector pinout unknown.

## Baud register driver

Candidate 0x4D80 mask 41 has coherent tail through 0x4DAC: calculates integer divider using clock and baud, extracts mantissa, subtracts 100 times mantissa via multiplication by -25 and shift 2, rounds fractional nibble with +50, writes halfword at USART+8 and returns. This matches N32 USART_Init SDK formula exactly. USART1 uses PCLK2 in matching SDK. The intermediate block(s) in 0x4D1C function remain unresolved; no measured APB2 clock or physical baud claim.

## CAN SDK comparison

Previously recovered CAN functions are consistent with N32 standard driver source:
- 0x1FA4 CAN_Init: initialization handshake and BTR assembly.
- 0x208C CAN_InitFilter: bank/mode/scale configuration.
- 0x21D4 CAN_ReceiveMessage: IDE/RTR, ID, DLC, data, FMI and FIFO release.
- 0x2324 CAN_TransmitMessage: select empty mailbox, construct identifier/DLC/data, set TXRQ.
- 0x23C8 CAN_TransmitSTS candidate: prior wrapper polls return code 1.
These are library-level matches, not evidence for new application-level CAN IDs or telemetry. CAN record layout and queue remain as previously documented.

Reference SDK: https://github.com/RT-Thread/rt-thread/tree/master/bsp/n32/n32gxx_lxx/libraries/N32G43x_Firmware_Library/n32g43x_std_periph_driver
Files: src/n32g43x_usart.c, inc/n32g43x_usart.h, src/n32g43x_can.c. Exact MCU model remains unknown.

Next: trace NVIC/USART RX interrupt, parser and potential writes to baud variable; distinguish SDK from application handlers. No adapter flashing, vehicle traffic or MT8163 Tools modification.
