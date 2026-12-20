# Owner's RZ-MZD05 V0112 backup and reference comparison

2026-12-20. The owner supplied `raise-backup.zip`, produced with the ESP32
V11 backup probe ([build 50615432326](https://github.com/14vvp93/mt8163_esp32/actions/runs/50615432326),
source ec5624f5b0399932e8a3e555a7dc713866e6b109).
The owner's original ZIP, binaries and session log remain private and
are not committed. The reference is
[razziedazzel's pinned stock V0113 backup](https://github.com/razziedazzel/mazda6-canbox-firmware/tree/17233a1e073b1f7e9e05caedfaeb0fd2ec31d441/stock-backup).
Its full-image SHA-256 matches the published manifest.

## Physical backup evidence

- ZIP CRC test passed. full-flash-128k.bin, pass1.bin and pass2.bin
  each contain 131072 bytes and are byte-identical.
- Full SHA-256: `e04e37d908134553b905fc105344be117a23f454343e9d4c8a9415711b9bd9c0`.
  The archive manifest matches.
- Session log SHA-256: `c7bafbe18063520aab499395d45fd131340b1c1b0c792bccddf53318e09c4221`.
  256 ordered 1024-byte blocks across two complete passes. Each block
  address, all 256 little-endian words and CRC-32 were reconstructed
  independently from the text and checked against the saved image.
  256 DONE lines, no STOP or ERROR lines.
- Every block reports DPIDR 2BA01477, CPUID 410FC241, DBG_ID 31244317,
  VTOR 08002800, RDP1=1, RDP2=0, FLASH_OB 03FFFC1E and final CTRL/STAT
  F0000040. All 256 clock enable and restoration pairs are 1014->1015
  and 1015->1014 respectively.
- This is strong physical acquisition evidence for the owner-provided
  backup. No independent write/restore qualification or subsequent
  functional test is implied.

## Exact image comparison

| Region | V0112 owner backup | V0113 reference |
| --- | --- | --- |
| Full size | 131072 | 131072 |
| Loader (08000000..080027FF) | 10240 | 10240 |
| App bytes from 08002800 | 21804 | 21788 |
| App end exclusive | 08007D2C | 08007D1C |
| Trailing FF bytes | 99028 | 99044 |
| Initial MSP, reset vector | 200026A8, 0800295D | same |
| Loader MSP, reset vector | 20001B68, 0800015D | same |

Loader **all 10240 bytes equal**, SHA-256
`8857c668574ec68f1119850e5e3514eb5727a54f7f114fb7793fa81abf52dd50`.
The target is IAP-RZ-00-0002-N12. The app version tags appear at full
offsets 4001 and 7B88 for V0112 and 4001 and 7B74 for V0113.
V0112 app SHA-256 `7db70f1483557f35a1fd127ace7d1185e5929b5d786981765fc10dc260522615`.
V0113 app SHA-256 `3d6d2f68e81bf8030ec029109cd9898067788e464104fdc34c8c4ca9ca8b0101`.
Same-position comparison differs in 12266 bytes across the app window;
the difference is inflated by instruction/data shifts. A halfword
sequence alignment matches 20706 of 21788 reference application bytes.
This is descriptive alignment only, not semantic-equivalence percentage.

## Actual V0112 RAM and CAN observer basis

Full image scatter descriptors start at 7B5C (V0112) and 7B48 (V0113).
The initialized 1524-byte RAM range at 20000000 is compressed in Flash
at 08007B7C (432 bytes) versus 08007B68 (433 bytes plus three zero pad
bytes). Independently decoded both full streams. Subsequent zero-init
range begins at 200005F4 and ends at 200026A8 in both. Initialized RAM
differs in 56 bytes including the version and relocated pointers.
The actual dispatcher literal points to 20000574.

| CAN ID | V0112 Thumb callback | V0113 Thumb callback |
| --- | --- | --- |
| 086 | 08004C2D | same |
| 285 | 08004CA1 | same |
| 2A0 | 08004CCD | same |
| 39E | 08004E89 | same |
| 3F3 | 08004EB1 | same |
| 400 | 08004EED | same |
| 401 | 08004F61 | same |
| 433 | 08004F89 | same |
| 43E | 08004FE1 | same |
| 445 | 08005071 | same |
| 470 | 08005175 | same |
| 482 | 080051A1 | same |
| 48B | 08005229 | same |
| 79D | 080053D9 | same |
| 7FF | 08003FF3 | 08003FF7 |

Both terminate with the zero/zero pair at 200005EC. Eleven of the
thirteen address-bounded intervals between consecutive ascending
callbacks from 086 through 79D are byte-identical. 445 differs in four
BL encodings to helpers shifted by four bytes; 470 differs in one B.W
encoding to a shifted helper. This is not a full callback semantic audit.
The 79D function end is not established by the next (lower) callback.

### Stock-preserving observer

The absolute dispatcher entry 08002CAC, consumer 08002CE0 and the
BL at 08002D26 to the dispatcher are confirmed in the owner's actual
image. The dispatcher instruction bytes and table-base literal match
exactly. Both consumer functions create the same 20-byte record and
32-byte frame; two BL destinations are relocated by 12 bytes.
The consumer's direct caller is 08007724 in V0112 versus 08007710 in
V0113. The original evidence used UPG file offsets including the
128-byte header; do not use those offsets as raw app offsets.

This confirms the prior first-update object's dispatch ABI on the
installed revision at the static instruction level. No branch was
patched, no target code built or written. Trailing FF space is measured,
not an allocation approval. The existing app startup uses RAM below
200026A8; runtime stack, additional memory, recovery programming,
reporting route and linked placement still require qualification.

## Reproduce

`python3 tools/reverse/audit_v0112_backup.py raise-backup.zip V0113-full.bin`
checks the user's original ZIP, exact hashes, all block records,
clock status, compressed RAM, dispatcher and BL edges. Local invocation
against the two actual inputs passed. Offline CI exercises synthetic
two-pass logs and seven corruption cases, the bounded decompressor
and Thumb BL decoding. It does not download or publish the owner's
files. No claim of post-backup physical operation or successful restore.
