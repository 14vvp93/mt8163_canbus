# CAN RX FIFO, receive queue and dispatch: contiguous disassembly

Firmware MZD-RZ-05-0113-N12.upg, 21916 bytes; original FW_DUMP job 145308428072. File offset base 0x08002780. This pass studies firmware only. LLVM ARMv7-M Thumb disassembly executed locally for ranges 0x560..0x5AD and 0x21D4..0x2261. Four block masks are unique under the local byte and literal constraints below, not proof of original key recovery.

## Recovered block evidence
- 0x580 mask 53: 41 f0 20 01 01 70 05 aa 69 46 09 48 02 f0 f5 fb 9d f8 0a 00 69 46 03 e0 0a 18 40 1c d4 72 c0 b2 08 28 f9 d3 08 46 ff f7 c1 ff 06 b0 10 bd 00 00 10 08 00 20 eb 00 00 20 30 b5 00 23 85 b0 1c 46
- 0x21c0 mask 30: 08 80 10 bd 00 64 00 40 50 0c 00 20 10 08 00 20 e8 00 00 20 10 b5 00 eb 01 13 d3 f8 b0 41 14 f0 04 04 14 72 d3 f8 b0 41 33 d0 e4 08 54 60 d3 f8 b0 41 04 f0 02 04 54 72 d3 f8 b4 41 04 f0 0f 04
- 0x2200 mask 106: 94 72 d3 f8 b4 41 24 0a d4 74 d3 f8 b8 41 d4 72 d3 f8 b8 41 24 0a 14 73 d3 f8 b8 41 24 0c 54 73 d3 f8 b8 41 24 0e 94 73 d3 f8 bc 41 d4 73 d3 f8 bc 41 24 0a 14 74 d3 f8 bc 41 24 0c 54 74 d3 f8
- 0x2240 mask 89: bc 31 1b 0e 93 74 39 b1 01 69 41 f0 20 01 01 61 10 bd 64 0d 14 60 ca e7 c1 68 41 f0 20 01 c1 60 10 bd 00 00 70 b5 2b 4c 4f f4 00 45 29 46 20 46 ff f7 3c fe e8 b3 a6 15 31 46 20 46 ff f7 36 fe

## RX record (20 bytes)
At file 0x21D4: FIFO mailbox base CAN1+(FIFO index<<4). RIR at +0x1B0, RDTR +0x1B4, RDLR +0x1B8, RDHR +0x1BC.
| Offset | Size | Field |
|---|---:|---|
| 0 | 4 | Standard ID, RIR>>21 if IDE=0 |
| 4 | 4 | Extended ID, RIR>>3 if IDE!=0 |
| 8 | 1 | IDE raw mask RIR&4 |
| 9 | 1 | RTR raw mask RIR&2 |
| 10 | 1 | DLC RDTR&15 |
| 11 | 8 | Data bytes extracted little-endian from RDLR/RDHR |
| 19 | 1 | Filter match index (RDTR>>8 truncated to byte) |

At 0x2246..0x2260 the routine releases the selected FIFO by setting RFOM bit 5 in RF0R (+0x0C) or RF1R (+0x10). The full reader has no UART forwarding. Earlier uncertain byte 19 is now explained as filter match index, not padding, for RX specifically. TX layout is separate.

## RX queue consumer
File 0x560 function: zeroes 20-byte stack record, calls queue predicate 0x2D6A on RAM 0x20000810, processes only when predicate returns zero. At 0x57E..0x584 sets bit 5 of RAM 0x200000EB. Calls 0x2D7A with queue pointer, stack destination and auxiliary status byte. Reads DLC at record+10; zero-fills data bytes [DLC,8) if DLC<8. At 0x5A6 BL 0x52C, the software CAN ID dispatcher. The consumer processes one record per call. Queue helper semantics and caller scheduling still require separate verification.

Earlier recovered IRQ path at 0x2178..0x21C2 calls 0x21D4 with FIFO index zero and RX buffer 0x20000C50, then 0x2D04 with size 20 and destination queue 0x20000810. The matching queue literal at 0x5B0 independently ties producer and consumer together. CAN TX queue 0x2000081C is separate.

## Implications
Hardware receive path reads raw standard/extended IDs, RTR, DLC, all eight mailbox data bytes, and FMI. The downstream dispatch at 0x52C selects ID and passes data and DLC to a matching handler from the 15-entry RAM table. No evidence of additional speed/RPM/cabin-temperature forwarding via this path. There could be other paths. Existing filter and nominal bitrate findings remain unchanged. No hardware test or firmware modification. Central recovery map has not been regenerated in this pass; this is separate new local evidence.

## Reproducibility
Local constraints and masks are recorded in firmware/rx_fifo_constraints.json. These anchors are derived from candidate disassembly, not independent cryptographic verification. No actual bus traffic or flashing.
