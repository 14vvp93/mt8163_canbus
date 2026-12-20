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
| 7D | 0768 078E 07B8 07DE 0804 0830 | 3,2,12,2,2,4 | SRAM fields relative to 20000038 |
| 69 | 1980 19B2 1B82 | 5 each | Block request, handshake, error respectively |
| 99 9A 97 | 1B1A 1B2C 1B36 | 4,9,4 | SRAM fields |
| 69 | 1D06 1FF0 21BC | 1,1,2 | Completion, status, progress |
| 69 | 218C | up to 33 | 87 plus application version and terminator or fallback |
| 69 | 21F2 | 21 | 86 plus 19 bytes at 08001001 and terminator |
| 67 | 222C | 4 | 2202 loads 40021000 from 223C. Four reads of +0x24 supply successive bytes, high first. |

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
