# Raise CAN filter and nominal bit-rate configuration

Firmware MZD-RZ-05-0113-N12.upg; job 145308428072 FW_DUMP. Flash base 0x08002780. All offsets below are file offsets unless RAM is explicitly specified. Partial block recovery, static evidence only.

## Boot configuration

Decompressed initial RAM:
- 0x20000014: ASCII MZD-RZ-05-0113-N12.
- 0x20000028: 7D 00 00 00 (125 as little-endian uint32).
- 0x20000504: 02 (previously identified protocol selector; not a live capture).

Block 0x5000 mask 13, boot function:
0x5018 06 48 LDR r0,[PC,#24] -> literal at 0x5034 = 0x20000028
0x501A 00 68 LDR r0,[r0]
0x501C FB F7 16 FB BL 0x64C
Block 0x640 mask 64, 0x64C entry PUSH and MOV r4,r0: preserves input as rate selector.

Block 0x700 mask 94 is a strong candidate: compares r4 to nominal values 500 (Thumb modified immediate 0xFFA), 250,125,100,83,33 at 0x712–0x72C. The 125 branch at 0x720 goes to 0x75E. A preceding special case has not been resolved. These are nominal selectors, not measured bus rates.

Block 0x740 mask 53 candidate: at 0x75E stores stack bytes at offsets +4,+5,+3, then loads prescaler candidate 8 at 0x76A and jumps to 0x79C. This block's mask and register liveness are not globally validated. Do not treat candidate timing fields as confirmed. Other candidate prescaler constants 15,18,45 are visible. Full APB1 clock configuration and consistency across all branches unresolved.

Block 0x780 mask 68:
0x79C STRH r0,[sp]
0x7A0 MOV r1,sp
0x7A2 MOV r0,r7
0x7A4 BL 0x1FA4.
Block 0x1F80 mask 30, 0x1FA4 entry sets CAN initialization request. Block 0x2000 mask 38 at 0x2024–0x203E assembles timing fields from structure bytes +2..+5 and prescaler halfword minus one. Block 0x2040 mask 45 at 0x2040 STR r2,[r0,#28] writes CAN_BTR; following code clears initialization request. This matches bxCAN initialization, independently corroborating the role of the boot selector.

Conclusion: initial nominal 125 setting is strongly established by initialized data and direct boot call. MS-CAN interpretation is consistent with Mazda BK, but exact physical baud requires verification of peripheral clock and selected timing fields or passive capture. No claim that all rate candidates are correct or usable.

## Filter configuration (strong static candidate)

Block 0x640 mask 64 sets r5=0 and r6=1. Intermediate blocks not fully recovered; register liveness at filter call not conclusively verified.

Block 0x780 mask 68 tail:
8d f8 26 50 8d f8 27 50 8d f8 28 60 ad f8 1c 50

Block 0x7C0 mask 85:
ad f8 20 50 ad f8 1e 50 ad f8 22 50 ad f8 24 50 8d f8 29 60 07 a8 01 f0 59 fc

Filter structure at SP+28: halfwords at +0,+2,+4,+6,+8 and bytes +10,+11 receive r5; bytes +12,+13 receive r6. BL 0x208C at 0x7D6. Matches STM32F10x StdPeriph CAN_FilterInitTypeDef layout. Assuming r5=0,r6=1: zero ID and mask, FIFO0, bank0, ID mask mode, 32-bit scale, enabled. Zero mask accepts all bits, including IDE/RTR bits. Final runtime filter state and any later changes unverified.

Block 0x2080 mask 61 at 0x208C loads bank number +10 and sets FINIT before clearing activation bit; block 0x2140 mask 11 has filter register literal 0x40006600 and clears FINIT. Consistent with CAN_FilterInit.

## Relevance to additional telemetry

The software dispatch table restricts processing independently of hardware filters. Default 125 selector and candidate accept-all filter strengthen the hypothesis that firmware ignores otherwise available MS-CAN data. This does not establish access to HS-CAN, actual speed, RPM, or measured cabin temperature. No original firmware modifications, flashing, or vehicle traffic. Next: verify APB1 clock and timing, trace unknown handlers and compare passive captures.
