# N12 IAP outbound frames

[Reference stock backup](https://github.com/razziedazzel/mazda6-canbox-firmware/tree/17233a1e073b1f7e9e05caedfaeb0fd2ec31d441/stock-backup).
The local full scan passed for the 10,240-byte loader identified by SHA-256 in
[the audit](../../../tools/reverse/audit_iap_tx.py). Reproduce with
`python3 tools/reverse/audit_iap_tx.py path/to/loader.bin`.
Offline Actions exercises a sparse instruction fixture plus missing and extra branch cases.
The binary is neither embedded nor downloaded in CI.

Offsets and commands are hexadecimal. Lengths are decimal payload bytes.
LLVM 17 Thumb disassembly identifies these direct references to frame builder 05A4.

| Command | Sites | Length | Source |
|---|---|---|---|
| 7D | 0768 078E 07B8 07DE 0804 0830 | 5 or 3,2,12,2,2,4 | SRAM fields relative to 20000038 |
| 69 | 1980 19B2 1B82 | 5 each | Block request, handshake, error respectively |
| 99 9A 97 | 1B1A 1B2C 1B36 | 4,9,4 | SRAM fields |
| 69 | 1D06 1FF0 21BC | 1,1,2 | Completion, status, progress |
| 69 | 218C | up to 33 | 87 plus application version and terminator or fallback |
| 69 | 21F2 | 21 | 86 plus 19 bytes at 08001001 and terminator |
| 67 | 222C | 4 | 2202 loads 40021000 from 223C. Four reads of +0x24 supply successive bytes, high first. |

The six 7D sites serve seven field pairs. The compare helper at 083C
returns 1 on any difference. Helper 085A copies the current bytes to
the adjacent previous-value slot before sending. Relative offsets
(current, previous, length) in decimal are (27,32,5), (13,16,3),
(1,3,2), (37,49,12), (5,7,2), (9,11,2), (19,23,4).
At 0740 the five-byte path branches to 0766, skipping the three-byte
setup at 0760. Both reach 0768. The regression checks both setups
and rejects loss of that branch. This is change reporting from fixed
SRAM slots. Field meanings and upstream producers remain unresolved.

The version path at 213C checks the cached marker. It clamps the byte at
08004000 to 31 and copies from 08004001. The reference application at
08002800 contains MZD-RZ-05-0113-N12 at file offset 1801.
The loader string is IAP-RZ-00-0002-N12. Neither path takes a caller-selected address.
The shared queue helper 0880 has callers at 054E (receive checksum path)
and 05E4 (frame builder). Counting only BL misses three tail branches.

No general Flash export was identified here. The scan covers direct BL, B.W
and unconditional narrow B encodings at halfword boundaries. It cannot prove
reachability, exclude indirect transfers, resolve every SRAM producer or
identify the installed V0112 loader. No physical traffic or target changes.
Next trace the writers of the SRAM fields independently of packet lengths.

## Origin and scheduling of 7D

The startup loop at 0180 uses descriptors from 2414 to 2434 (exclusive).
The first descriptor calls 1788 to copy 196 bytes from 08002434 to
20000000. The second clears memory starting at 200000C4, outside this
block. Thus file offsets 246C..24A8 initialize 20000038..20000074.
The selector starts at zero. Every current field initially equals its
shadow. These are initial values, not captured vehicle readings.

| Current SRAM | Shadow SRAM | Initial bytes (hex) | Checked on |
|---|---|---|---|
| 20000045 | 20000048 | 08 00 00 | selector 0 |
| 20000053 | 20000058 | 03 00 00 00 00 | selector 1 |
| 20000039 | 2000003B | 01 00 | both |
| 2000005D | 20000069 | 04 followed by 11 zeros | both |
| 2000003D | 2000003F | 05 00 | both |
| 20000041 | 20000043 | 06 00 | both |
| 2000004B | 2000004F | 09 00 00 00 | both |

Vector B8 points to 11F4. On accepted events, 1274..1288 sets bit 4
of 20000006 when the counter reaches 100. This is an event count, with
no measured time conversion. The loader loop at 228C calls 1848.
18BC..18CA consumes the bit and calls 0674. If bit 7 of 20000008 is
clear, 0680 branches to 0714. The other route at 067C goes to 1A98.
Initialization through 19FA to 1A14 clears this mode bit at 1A88..1A90.

071A selects the three-byte comparison when zero and the five-byte
comparison otherwise. 071E and 0744 toggle the selector. Both paths
rejoin at 076C. Five pairs are then compared on each visit. Shadows
are updated before queueing, so an attempted send does not prove delivery.

The offline model checks both starting phases across all 128 change
masks, two additional unchanged visits and all 60 single-byte changes.
The optional pinned-image check verifies the startup mapping, initial
bytes and four dispatch edges. No instruction emulation or physical
traffic is claimed. A bytewise search finds the only literal pointer
inside the 61-byte region at 0838 (the base). Runtime producers of new
current values remain unconfirmed. Computed addresses and aliases are
not excluded. Nothing in this path establishes arbitrary Flash readback.
