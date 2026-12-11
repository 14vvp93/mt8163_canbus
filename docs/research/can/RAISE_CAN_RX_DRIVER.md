# Raise CAN RX driver and software dispatch

Source: MZD-RZ-05-0113-N12.upg (21916 bytes), FW_DUMP job 145308428072. Flash base 0x08002780. Recovered block masks are locally corroborated by instruction continuity and known register offsets, not a globally validated firmware decryption.

## Receive mailbox

File 0x21D4 (block 0x21C0 mask 30):
```
10 b5 00 eb 01 13 d3 f8 b0 41 14 f0 04 04 14 72 d3 f8 b0 41 33 d0 e4 08 54 60 d3 f8 b0 41 04 f0 02 04 54 72 d3 f8 b4 41 04 f0 0f 04
```
The function computes r3 = r0 + (r1 << 4) and reads FIFO mailbox RIR at offset 0x1B0. Extracts IDE bit 2 to structure byte +8, extended ID path from RIR, RTR bit 1 to +9 and DLC low nibble from RDTR at +0x1B4. Standard ID path is in the following block(s); not fully verified.

Block 0x2200 mask 106:
```
94 72 d3 f8 b4 41 24 0a d4 74 d3 f8 b8 41 d4 72 d3 f8 b8 41 24 0a 14 73 d3 f8 b8 41 24 0c 54 73 d3 f8 b8 41 24 0e 94 73 d3 f8 bc 41 d4 73 d3 f8 bc 41 24 0a 14 74 d3 f8 bc 41 24 0c 54 74 d3 f8
```
Reads data from RDLR (+0x1B8) and RDHR (+0x1BC); successive shifts by 8, 16, 24 and STRB instructions extract individual bytes into the receive structure. This is a bxCAN FIFO receive routine, separate from UART and software ID selection. End of function and callers not fully resolved.

## Software ID dispatch

File 0x52C, block 0x500 mask 54:
```
30 b4 0b 4a 01 7a 09 b1 43 68 09 e0 03 68 07 e0 99 42 04 d1
```
Loads RAM table pointer from literal 0x55C = 0x20000574. Reads byte +8 of supplied structure (IDE candidate) and selects word +4 (extended identifier) or +0 (standard identifier). Compares selected ID to table entry.

File 0x540, block mask 65:
```
81 7a 52 68 30 bc 0b 30 10 47 08 32 11 68 00 29 f4 d1 54 68 00 2c f1 d1 30 bc 70 47
```
On match, reads structure byte +10 (DLC), loads function pointer at table entry +4, passes pointer to data at structure +11 and branches to handler. On mismatch advances table pointer by 8 bytes. Terminates on zero ID and zero handler. The recovered table contains 15 entries including 0x7FF (handler semantics uncertain). No unconditional forwarding of unmatched IDs occurs in this dispatch routine. Other paths have not been ruled out.

## Hardware filter configuration

Block 0x2140 mask 11 has literal 0x40006600 at 0x2150 (CAN1 filter registers) and 0x40006000 at 0x2154. Preceding candidate blocks include bitfield updates at offsets consistent with bxCAN filter register bank. Exact selected masks, acceptance mode, bank values, FIFO assignments and caller arguments not yet established. Cannot claim accept-all filters or a specific physical bus bitrate from these literals alone.

## Consequences

- RX hardware reading and software ID selection are distinct paths.
- A frame can reach the receive routine yet not match a known ID handler, subject to hardware filter acceptance.
- No new speed, RPM or measured cabin temperature data identified in this pass. No evidence that arbitrary diagnostic frames reach an application decoder.
- Next static work: recover RX interrupt callers, resolve filter initialization inputs and CAN_BTR writes; then compare the configured bus and accepted IDs with Mazda BK captures.
- No adapter firmware, vehicle, or MT8163 Tools modification; no hardware validation performed.
