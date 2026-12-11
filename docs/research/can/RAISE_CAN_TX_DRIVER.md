# Raise CAN TX driver evidence

Source: firmware MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072. Flash base 0x08002780. Addresses below are file offsets unless explicitly labeled RAM. Static analysis only; no live CAN transmission.

## Queue and conversion

- 0x245C (block 0x2440 mask 36): MOV r1,r0; MOVS r2,#20; LDR r0,[0x2468] = RAM 0x2000081C; B.W 0x2D04. Enqueues a 20-byte custom structure.
- 0x600 block mask 43: BL 0x2D6A; CMP r0,#0; conditional branch. Then BL 0x2D7A with queue RAM 0x2000081C, destination RAM 0x20000C28, and stack pointer output argument. At 0x616–0x61C, r0 and r1 initially both load the literal at 0x630 (0x20000C28); add 20 to r1; BL 0x246C. This is RAM-to-RAM conversion, not a CAN register read.
- 0x620–0x626: r1 = RAM 0x20000C28 + 20, r0 = 0x40006400 (CAN1); BL 0x874.
- 0x246C (mask 36): loads custom offset 8 and stores at converted offset 10 (DLC). Loads custom offset 9, shifts left by 2, stores at converted offset 8 (IDE). Loads offset 10 and stores at converted offset 9 (RTR). Reads ID halfword at custom offset 0.
- 0x2480 (mask 79): stores ID and extended ID words, copies bytes from offset 11 to offset 11, bounded by converted DLC, fills unused data bytes with zero. Thus the internal structure differs from STM32 StdPeriph CanTxMsg field ordering. Custom layout: ID at 0, extended ID at 4, DLC at 8, IDE at 9, RTR at 10, data at 11. IDE semantics inferred from conversion.

## Hardware transmit wrapper

Block 0x840 mask 22:
0x874 70 b5: PUSH {r4,r5,r6,lr}
0x876 0d 4d: LDR r5,[literal 0x8AC]
0x878 06 46: MOV r6,r0
0x87A 00 20: MOVS r0,#0
0x87C 28 70: STRB r0,[r5]
0x87E 4f f6 ff 74: MOVW r4,#0xFFFF (continues into next block)

Block 0x880 mask 58:
0x884 BL 0x2324
0x888 STRB r0,[r5]
0x894 BL 0x23C8 (r0 = CAN base, r1 = mailbox)
0x898 CMP r0,#1
Wrapper decrements a finite counter and polls transmit status; returns success/failure. Exact time duration not established.

## bxCAN mailbox driver

Block 0x2300 mask 64: plausible driver entry 0x2324, PUSH {r4,r5,lr}; MOV r2,r0; loads [r2,#8] (TSR) and tests empty-mailbox bits. 
Block 0x2340 mask 78 contains:
02 20 02 eb 00 12 d2 f8 80 31 03 f0 01 03 c2 f8 80 31 0b 7a 73 b3 d2 f8 80 41 4d 68 1c 43 4b 7a 43 ea c5 03 1c 43 c2 f8 80 41 8b 7a 03 f0 0f 03 8b 72 d2 f8 84 31 23 f0 0f 03 c2 f8 84 31 d2 f8
Mailbox index contributes 16-byte stride to r2. Accesses offsets 0x180 (TIR), 0x184 (TDTR), standard/extended ID fields and DLC.

Block 0x2380 mask 75:
84 31 8c 7a 23 43 c2 f8 84 31 cb 7a cc 68 43 ea 04 23 c2 f8 88 31 cb 7b 09 69 43 ea 01 21 c2 f8 8c 11 d2 f8 80 11 41 f0 01 01 c2 f8 80 11 30 bd 04 20 30 bd d2 f8 80 31 4c 7a 23 43 0c 88 43 ea

Writes to mailbox +0x184, +0x188 (TDLR), +0x18C (TDHR). Reads TIR at +0x180, ORs bit 0 (TXRQ), writes TIR back, returns. This independently supports hardware CAN transmit rather than merely a software queue.

## INFO linkage

Prior analysis: file 0x2E60 UART 0x06 handler updates CAN 0x28F buffer at RAM 0x200004A0, data[4] bit 3, gated by CAN 0x401. Periodic selector at file 0x4E90 queues 0x290, 0x291, 0x292, 0x28F on counter values 2,4,6,8. BL 0x245C at 0x4EB6. Absolute scheduling interval unknown.

This establishes a static path to the bxCAN transmit mailbox. It does not prove actual transmitted frames, bus ACK, display response, reset, or native PREV support. Full firmware decoding remains incomplete. No adapter or MT8163 Tools modifications.
