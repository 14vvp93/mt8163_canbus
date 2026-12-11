# Service 0x97, CAN 0x79D and CAN RX cross-references

Source MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072. File offsets. Static analysis only. All 128 block permutations enumerated at all 343 block offsets; aligned 32-bit literal matches and in-block Thumb BL/B.W targets enumerated. Local clang ARMv7-M and llvm-objdump actually executed for selected recovered blocks in this pass. No global mask promotion.

## CAN 0x79D

Blocks 0x2C40 mask 28, 0x2C80 mask 34, 0x2CC0 mask 112. Mask 34 has coherent branch destinations and both matching N32 GPIO_SetBits (0x3D16) and GPIO_ResetBits (0x187C); mask 38 has inconsistent control flow and mismatched helper target. At 0x2C58 entry sets RAM 0x20000404 bit0 unconditionally. If RAM 0x200000EC bit7 set, returns without normal updates. Otherwise maps input byte0 bit0 to RAM 0x200000EB bit3, bit1 to bit1, bit2 to bit2 and bit6 to bit0. Input bit2 sets/clears GPIO mask 0x2000 at base 0x40011000 (GPIOC, PC13 under N32 mapping). Physical external function unknown. Byte1 is tested but no further action in recovered tail. This is a status/control handler, not generic telemetry forwarding.

## CAN RX cross-reference scan

Only aligned literal matches of 0x20000810 (RX queue): 0x5B0 and 0x21CC. Both corroborated known consumer and producer. Only aligned literal match of 0x20000C50 (RX staging record): 0x21C8. Direct branch matches to CAN reader 0x21D4: 0x21AE mask80 only; to CAN dispatcher 0x52C: 0x5A6 (8 possible masks including known53); to queue consumer 0x560: 0x4F90 (masks33,97). Disassembled mask97 at 0x4F80: coherent conditional flag clear, calls 0x105C, 0x560, 0x5FC, 0xDD0, 0xAC8, then tail branch 0x1858, balanced pop r4/lr. Mask33 has inconsistent stack restore. This gives scheduler link between RX, TX, UART RX and additional processing. Other calls to shared queue helper 0x2D7A do not alone imply use of CAN RX queue. Scan excludes cross-block instructions, indirect references, computed addresses and nonliteral accesses, so it cannot prove absence of other consumers.

## Service output and GPIO sequence

Existing mask81 for blocks 0x51C0 and 0x5240, new coherent mask81 for 0x5200, existing mask48 at 0x5280. Disassembly:
- 0x51D8 sends UART 0x99, 4 bytes from RAM 0x20000030 when a counter reaches at least 2.
- 0x51DC onward conditionally configures five pins masks 4,16,32,64,128 via GPIO_InitPeripheral 0x3BAC, mode1, alternate15, current field0x11; r8 port base not yet verified. One-time flag at [r5+1].
- 0x5272–0x5278 sends UART 0x9A, length9, RAM 0x20000C64.
- 0x527C–0x5282 sends UART 0x97, length4, RAM 0x20000404.
- 0x5286 clears those four status bytes with r6 (value not established in this fragment); 0x529A tail branches to CAN TX enqueue 0x245C with pointer 0x20000C6D.
- These are distinct buffers, not confirmed CAN RX record forwarding. Prefix gating of this routine and exact purpose remain unresolved.

All-permutation aligned literal scan for RAM 0x20000C64 finds 0x3FB4 (masks20–23) and 0x52B4 (8 masks including known48). Candidate block 0x3F80 mask23 has second call to send 0x9A length9 at 0x3FA6; candidate control flow not yet independently confirmed. Investigate 0x3F3C and callers for writers. Adjacent placement after CAN RX record at 0x20000C50 is not evidence of shared content.

## Conclusion

No generic CAN sniffer established. 0x97/0x99/0x9A appear to be a service/test path with GPIO and TX activity; cannot yet identify the exact test or 0x9A payload. No new speed, RPM or actual cabin temperature output established. Next resolve 0x3F3C, 0x5100–0x51C0, and 0x20000C64 writers. Do not issue service commands on a live adapter; no firmware modifications or hardware tests.
