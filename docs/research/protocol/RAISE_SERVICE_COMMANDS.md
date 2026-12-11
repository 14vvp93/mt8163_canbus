# Raise service commands and raw CAN investigation

Source MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072. File offsets throughout. Offline only. This pass prioritizes whether service commands expose MS-CAN raw frames.

## Reset path

The idle-byte recognizer at 0x52FC and a guarded subcommand of UART D9 both branch to 0x0F58. Recovered block 0x0F80 mask 88 (decimal), contiguous with prior 0x0F40 mask 94. Actual local clang ARMv7-M/llvm-objdump disassembly performed this pass:
- 0x0F58 calls 0x38A8, compares return to 1; equal goes to infinite loop at 0x0F94.
- Otherwise calls 0x3B44, 0x3A58 (arguments fixed flash address 0x0801F800 and 0x61), and 0x3A48. Exact flash helper semantics not independently completed.
- 0x0F72 CPSID i; stores 0x08000000 at SCB VTOR (0xE000ED08).
- 0x0F80 reads AIRCR at VTOR+4; preserves bits 0x700, ORs 0x05FA0004, writes AIRCR, executes DSB and loops.
This is a software system reset, consistent with an update/bootloader entry request. Actual bootloader absent from analyzed app image; marker semantics and resulting boot mode not proven. Do not issue these sequences on a live adapter.

## UART commands

Actual local disassembly of 0x3580–0x3632 using masks 89,22,85:
- 0x90: first byte 0x31 returns 6-byte EQ reply. First byte 0xD9 calls 0x9B4 then tail calls 0x978. Other values return.
- 0xD9: first byte 6 tail calls 0x9B4; first byte 7 tail calls 0x978; a guarded first-byte-1 branch can enter the reset routine. Other cases return.
- 0x97: guarded branch sets bit 7 in RAM 0x2000002F and 0x200000EC if bit 0 of RAM 0x20000404 is already set and signature matches. Always sets bit 2 in RAM 0x20000404. Downstream readers not traced yet; not a confirmed sniffer switch.

## Service response 0x69

New local masks 0x0940=21, 0x0980=65, 0x09C0=64, 0x0A00=54. Actual local clang/llvm-objdump disassembly of 0x0978–0x0A29 confirms coherent stack usage, fixed literals, loops, calls and returns. No central recovery-map promotion.

0x0978 constructs 20-byte payload: first byte from flash word at 0x08007B34; copies 19 bytes from initialized RAM 0x20000014 (firmware version string MZD-RZ-05-0113-N12 and adjacent bytes). Sends UART ID 0x69 through 0x0DFC at 0x09A4. The exact first byte not asserted here.

0x09B4 constructs another 0x69 reply: first byte 0x86; invokes helper 0x45BC using fixed flash address 0x08001000 (outside app image), takes low byte of result as length, clamps at 31. Reads successive words through same helper, unpacks them into stack byte buffer, copies bytes after length into output, includes terminator, calls 0x0DFC at 0x0A20. Helper implementation not fully recovered, so flash read and metadata interpretation remain strong candidates, not fully verified. No CAN record, receive queue pointer or caller-supplied address occurs in recovered response routine. Exact data at 0x08001000 unknown.

The D9 request therefore produces service/identification responses, not a generic CAN dump in recovered branches. No new speed/RPM/cabin-temperature data demonstrated.

## Next
Trace readers of flags set by 0x97, CAN 0x79D, and any alternate consumers of CAN RX queue 0x20000810. Compare against actual MS-CAN captures when available. Absence of sniffer functionality in these branches does not prove absence in entire firmware. No firmware modifications, hardware probing, flashing or live traffic.
