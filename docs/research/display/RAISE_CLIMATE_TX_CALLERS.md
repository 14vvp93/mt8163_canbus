# Fixed FD 0x28 caller audit and climate status consumer

Source MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072. File offsets. Offline analysis only.

## Exhaustive direct-reference extension

Enumerated all 128 permutations at all 64-byte application blocks (0x200 through 0x53BF).
- In-block BL/B.W scan to 0xDFC and 0xEE0: previous candidate list unchanged, no established ID 0x28 caller.
- Cross-block BL/B.W scan: combined distinct possible first and second halfwords from adjacent blocks; no matching target 0xDFC or 0xEE0.
- Narrow B scan: candidate addresses 0xD38, 0x1142, 0x117E, 0x12B8, 0x1390. None corroborated as a real transfer to either function under prior recovered context. 0xD38 conflicts with parser mask85; 0x12B8 conflicts with prior mask71; the two 0x1140-block hits require different masks.
- Aligned pointer scan for 0x0800357D and 0x08003661: no match.
These are necessary-pattern searches, not complete data-flow analysis. Computed command IDs, computed function pointers, unresolved candidate masks and other call conventions remain possible. Cannot conclude that 0x28 is dead code.

## Independent TX disassembly

Actually assembled and disassembled the contiguous ranges 0xDFC–0xF23 and 0xAC8–0xBBF with clang ARMv7-M and llvm-objdump during this pass. Confirmed the special fixed FD branch at 0xE58–0xE7C enqueues FD + payload + sum(payload) with total length N+2, and ordinary mixed/standard paths described in RAISE_UART_TX_PROFILES.md.

At 0xAC8 loads RAM selector 0x20000504. Selector2 branches to 0xB94; selector1 to 0xAE4. Selector2 consumes one record from queue 0x20000CFC via 0x2D6A and 0x2D7A, using stack buffer and byte length at SP+0x40. Loop 0xBB2–0xBBA sends bytes through USART helper 0xF30. Tail across 0xBC0 uses prior mask53 and restores stack. Selector1 uses same TX queue (base 0x20000C70 + 0x8C), with additional state and retransmission logic, not a demonstrated CAN RX reader. No direct climate-packet assembly in the verified TX consumer.

## Climate status candidate

New local masks 0x1E00=59 and 0x1E40=23. Actually disassembled 0x1E08–0x1E5B with llvm-objdump. Candidate has balanced stack and coherent local branches. Literal 0x1E5C = 0x200003FC (A). At 0x1E10 calls 0x248 with r0=A+4, r1=A, r2=4. Exact semantics of helper 0x248 not verified, so conditional meaning unknown. On nonzero return copies 4 bytes from A to A+4 (0x20000400); updates RAM 0x200003C7 from A[1] as follows: destination bits7,4,3,6 receive source bits0,2,6,5 respectively; source bit7 selects destination bit2 set/bit5 clear or inverse. No UART call in this routine. First eight bytes of block 0x1E00 and caller scheduling remain unanchored; do not promote mask globally. This is a candidate internal climate/status change path.

Also disassembled 0x1480 mask49, 0x14C0 mask37, 0x1500 mask60. The first candidate contains an undecodable instruction and incoherent register use, so its purported temperature conversion cannot be accepted. The latter blocks contain segment-bit updates and a balanced return followed by climate and segment literals, but full producer/consumer connection still requires recovery. No verified second numeric field (0x200003CD) reader.

## Conclusion

No new physical sensor or raw CAN forwarding path established. The fixed FD capability is real, actual use in this application remains unproven. Prioritize a bounded remaining data-flow pass over repeatedly enumerating the same direct call sites; confirm vehicle-specific UART and CAN captures when hardware becomes available. No original firmware changes or live traffic.
