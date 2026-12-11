# Raise INFO display modes

Source: MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072, source SHA256 263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074. Flash base 0x08002780. Code addresses are file offsets. Offline analysis only.

## Recovery

Locally ran clang ARMv7-M and llvm-objdump on candidate blocks: 1900:57, 1940:72, 1980:102, 19C0:88, 1A00:92, 1A40:94, 1A80:82, 1AC0:4, 1B00:104, 1B40:111, 1B80:0, 1BC0:84. Masks are decimal. Selected via coherent control flow, register use, repeated decimal division idioms, digit helper targets and RAM literals. Instructions cross block boundaries at 19FE, 1A3E, 1BBE; join halfwords before decoding. Candidate masks are not globally authenticated.

Literal at 1BF8 = 0x20001156, loaded into r12 at 1904; literal at 1BFC = 0x200003B4, loaded into r5 at 1908. 190C–1948 clears selected segment bits at buffer offsets 0,3,4,5,12. 194C reads base+13 (0x200003C1). Branches distinguish modes 0 through 4 and return without digit formatting for other values. This is the same RAM counter previously traced in the UART 0x06 INFO press handler.

## Mode-specific fields

| Mode | RAM input | Width | Evidence |
|---|---|---|---|
| 0 | 0x200003BB, 0x200003BC | 8 bits each | 19B6, 19C0, 19CE, 19D8: tens and units of each byte |
| 1 | 0x200003E8 | 16 bits | 19F4, 1A1A, 1A5A, 1A80 |
| 2 | 0x200003D6 | 16 bits | 1AAA, 1AC6, 1AF6, 1B10 |
| 3 | 0x200003D8 | 16 bits | 1B2A, 1B44, 1B50, 1B72 |
| 4 | 0x200003C8 | 8 bits | 1992, 1BB0, 1BEE |

Mode 0 also reads base+5 at 19A8 and sets a segment if >=5. Mode 1 and 2 compare unsigned input against 10000, select decimal formatting with divisors 1000, 100, 10 and suppress leading digits as applicable. Mode 3 uses an invalid/special threshold of 2000 (1B2C), and ordinary four-digit formatting below it. Mode 4 uses a special threshold >=253 (1994) and otherwise formats up to three decimal digits; base+21 (0x200003C9) changes indicator bits. Digit helpers at 16B8,176C,1C00,1C7C match the previous segment mapping. Selector 11 blanks digits, selector 10 leaves special segments; the routine tail at 1A3A restores registers and branches to 1C7C.

These are numeric display data paths, not verified physical quantities. The mode number alone does not prove which page corresponds to range, average speed or consumption. The two CAN 0x433 numeric destinations 0x200003C2 and 0x200003CD are not directly read in this routine. Indirect transfer remains possible. Next trace writers of the five mode inputs and the transmission consumer of segment buffers at 0x20001148 and 0x20001156. No live captures, original firmware modifications or MT8163 Tools changes. Central recovery map unchanged.

## Producer closure

See [numeric source closure](N12_NUMERIC_SOURCE_CLOSURE.md) for confirmed UART85/CAN400 source offsets and separation from direct AMB rendering.
