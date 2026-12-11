# UART queue capacities and passive telemetry budget

Source MZD-RZ-05-0113-N12.upg from Actions job 145308428072, fully decoded using whole_image_codec.mjs. Reopened RAISE_UART_TX_PROFILES.md. Actual clang/LLVM disassembly performed on excerpts at 0xC04, 0x2CF8 and 0xB94. The first manually copied queue excerpt omitted two bytes; corrected from the source and re-disassembled before interpreting exact addresses.

## Queue initialization

At 0xC82..0xC8D: r1=0x20000E08 from literal, r2=r7=0x200 (r6=1, r7=r6<<9), r0=r1-0x118=0x20000CF0. Calls queue initializer 0x2CF8. RX buffer 512 bytes.

At 0xC8E..0xC99: r1=0x20001008, r2=arithmetic shift right of r4=0x40013800 by 22, i.e. 0x100 (256, NOT 1024), r0=r1-0x30C=0x20000CFC. TX buffer 256 bytes. Initial preliminary size 1024 corrected by actual ASRS decode and arithmetic.

Descriptor layout: backing pointer +0, read index u16 +4, write index u16 +6, capacity u16 +8. Initializer 0x2CF8 zeros both indices.

## Enqueue and dequeue

0x2D04 computes free space from read/write indices modulo capacity, reserves one empty byte to distinguish full and empty. Requires free space strictly greater than frame length N because each record stores a one-byte length prefix and N bytes. Otherwise returns 0 before copying anything; success returns 1. No eviction or priority handling shown. At 0x2D64 commits write index. 0x2D6A tests equality of indices. 0x2D7A dequeues a complete record, clears consumed bytes, advances read index. The UART framing routine 0xDFC tail-calls enqueue, with no internal retry. Do not assume all callers inspect return value.

0xB94 pops one TX frame per invocation into a 64-byte local frame buffer, length at SP+0x40. No observed length guard before the queue copy. Sends each byte through 0xF30. That helper polls peripheral flag 0x80 before sending and flag 0x40 afterward, using USART flag/read and data write helpers. These are consistent with TXE and TC; transmission is synchronous, not DMA. The firmware has a selector at 0xAC8 which calls/tail-calls TX handler 0xB94 for the current mixed profile. Direct calls to selector at 0x4F32 and 0x4FA0. Real scheduler jitter and CPU load not measured.

## Extension budget (design proposal only)

At existing nominal 19200 baud 8N1: 1920 bytes/s total, 0.521 ms/byte minimum serialization time. Example additional payload of 8 bytes plus 4 framing bytes: 12 bytes on wire, 13 bytes in queue, 6.25 ms minimum serialization. At 5 Hz =60 bytes/s (3.125% nominal line budget); at 10 Hz =120 bytes/s (6.25%). This is an estimate, not measured spare capacity. Prefer one aggregate frame at a conservative 5 Hz, only if stock traffic permits, drop additional updates on congestion, preserve stock messages, never wait for free queue space or introduce CAN transmissions. Actual protocol command allocation and signal mappings not chosen. Additional telemetry must not be sent from CAN IRQ. No firmware modification, new hardware, live traffic or flashing.

Next: verify scheduler timing and existing UART call sites/packet lengths; assess passive signal availability using actual vehicle captures and prepare isolated tests before any patch is selected.
