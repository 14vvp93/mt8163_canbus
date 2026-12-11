# Raise display SPI transport

Source: MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072, previously recorded source SHA256 263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074. Addresses below are file offsets unless otherwise stated. Reconstructed selected raw blocks from the job log and independently disassembled with clang ARMv7-M and llvm-objdump. Local candidate masks (decimal): 0x4140:41, 0x4180:75, 0x41C0:3, 0x4200:123, 0x4240:7, 0x4280:101, 0x45C0:46. The cross-block BL at 0x41FE resolves to 0x4170. Central recovery map unchanged.

## Peripheral byte transfer

0x4170 pushes r4-r6,lr; 0x4172 loads r4 from literal 0x41A0 = 0x40013000, consistent with SPI1. 0x4174 saves outgoing byte in r5.
- 0x4176–0x4180: poll helper 0x45E2 with mask 2 until nonzero.
- 0x4182–0x4186: write outgoing value using 0x45F4.
- 0x418A–0x4194: poll helper 0x45E2 with mask 1 until nonzero.
- 0x4196–0x419E: read via 0x45F0, return low 8 bits.
- 0x45E2–0x45EE: read halfword at peripheral+8, TST with caller mask, return boolean.
- 0x45F0: LDRH r0,[r0,#12]; BX LR.
- 0x45F4: STRH r1,[r0,#12]; BX LR.

This is an SPI-style TXE/RXNE polled full-duplex byte exchange, not a bxCAN or UART data transfer. No software timeout in this byte helper. The actual SPI frequency, CPOL, CPHA, data width configuration and external receiver remain unresolved.

## Complete transport flow

0x41A4 arguments: first GPIO selector, second GPIO selector, command byte, buffer pointer, length. The recovered blocks 0x41C0 and 0x4200 connect every branch from 0x41BE through 0x4252.
- 0x41BE–0x41F4: select auxiliary GPIO helper calls based on first selector 0,1,2.
- 0x41F6: delay argument 20; 0x41FE: send command byte through 0x4170; delay 40; call GPIO helper with mask 0x40; delay 40.
- 0x4218–0x4250: second GPIO selector 3,4,5; all paths reach index initialization 0x4252.
- 0x4256–0x427E: helper with mask 0x40, transmit one buffer byte via 0x4170, delay 20, alternate helper with mask 0x40, delay 40, increment index, loop while index < length.
- 0x4280–0x429E: delay 60; finish auxiliary GPIO calls with masks 0x10, 0x04 and 0x40.

Prior selector caller 0x1D02 passes length 14 and second selector 4 for each of the three segment buffers (see RAISE_SEGMENT_TRANSPORT.md). Thus each call emits one command exchange followed by fourteen data exchanges, subject to SPI readiness. Command-to-buffer mapping: 0x80 -> 0x2000113A; 0x90 -> 0x20001156; 0x00 -> 0x20001148. No claim that commands are display RAM addresses.

## GPIO and delay caveat

Literal 0x42A4 = 0x40010800. Candidate 0x1840 mask 64 yields 0x187C STR r1,[r0,#0x28]; BX LR. Candidate 0x3D00 mask 116 yields 0x3D16 STR r1,[r0,#0x18]; BX LR. The decoded offsets do not match the usual STM32F1 BSRR/BRR pair (0x10/0x14); therefore do not label the helpers as pin set/reset or claim a specific MCU register map yet. Recheck these candidates and chip family. Masks 0x04,0x10,0x40 are observed arguments, not verified physical pin roles.
0x3634 with prior masks 85/44 is a nested decrement/count busy loop (inner count 17); the delay arguments above are raw counts, not verified microseconds.

Next: identify SPI initialization / clock configuration and selector scheduler, then correlate external receiver and the INFO page labels. No firmware changes, hardware tests, live vehicle frames or MT8163 Tools changes.
