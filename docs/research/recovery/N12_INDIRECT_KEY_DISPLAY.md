# N12 indirect key route and display call audit

Original MZD-RZ-05-0113-N12, archived FW_DUMP job 145308428072. Reconstructed all 21916 bytes via popcount/permutation and 1524 initialized RAM bytes (433 compressed bytes). Manually decoded relevant Thumb halfwords and inspected the format-2 control-flow inventory. No fresh LLVM disassembly or full hash computation in this pass; original SHA256 gate remains in inventory tool. File offsets unless RAM addresses explicitly given.

## Four indirect control transfers

- 548 BX r2: CAN dispatch at 52C compares record identifier against 8-byte RAM table entries at 20000574; loads target at entry+4. The 15 entries are already seeded in inventory.
- CE4 BX r2: UART dispatch uses RAM 2000050C and 8-byte records; command match selects entry+4, advances payload pointer. Twelve entries already seeded.
- 3DB8 BX r2: **steering key route recovered**. 3D64 selects tables by r2 values 2,3,4,5,6,7,8,10; 3D88..3DA4 load literal pointers at 3DD0..3DEC. 3DA8 compares 32-bit entry key against r0, 3DAE reads raw code at entry+4, 3DB0..3DB8 load callback at entry+8 and tail-branch. 3DBA advances 12 bytes, terminates at zero key/raw/callback. r1 is retained into callback. 39 initialized callback pointers all target 47B4. No direct branch to 47B4 needed. Actual callers 3E66 and 3E96 (verify exact offsets against inventory), from analog processing routine 3DF0. This is an internal route from ADC-oriented processing, not CAN MODE/PREV/NEXT frames.
- 435E BLX r0: routine 4324 snapshots halfword countdowns from RAM base 200000F0, checks nonzero values against elapsed argument, clears expired countdown and loads a callback through a separate pointer array. The exact loop bound and base need independent instruction decoding. Initialized pointer at F4 = 08006AFD -> 437C. This is a candidate callback dependency, not yet a fully resolved runtime dispatch. 1046 tail B.W 4324 passes r0=1. No assumption that arbitrary RAM callbacks are valid.
 
## Key table data

Eight RAM tables, 12-byte records, initial leading FFFF entry with zero callback, zero termination. Selector mapping 2->108,3->150,4->198,5->1E0,6->24C,7->294,8->2DC,10->324 (offsets relative to 20000000). Seven tables have common values 4096/0,1110/1,837/2,291/3 (decimal key/raw). Selector 5 differs:

| Comparator key (decimal) | Raw callback code | Existing stock UART interpretation |
|---:|---:|---|
| 3422 | 00 | release |
| 2752 | 16 | mute |
| 2176 | 11 | MODE |
| 1470 | 12 | PREV or NEXT depending on profile |
| 969 | 13 | NEXT or PREV depending on profile |
| 536 | 14 | volume up |
| 225 | 15 | volume down |

Raw codes in last two columns are hexadecimal. These are stored comparator keys, not proven ADC thresholds/voltages. 3DF0..3EB0 processes analog-related state at RAM 20000060; calls additional helpers, then traces stable state via 3D64. Need independently determine exact ADC channel, classification windows, selector source, debounce and press/release behavior. No physical input simulation. No automatic firmware integration. Existing isolated 47B4 model remains unchanged. The earlier assumption that MODE/PREV/NEXT must originate from MS-CAN is no longer justified.

## Display call closure

Format-2 map finds 12AC -> 1518 (tail at 1348), 1900 (1352), 1390 (136C); only direct calls to 1570 from 1390 at 14B0 and 1518 at 154E. 1518 supplies FE (blank); 1390 supplies AMB/setpoint raw value. No alternative signed conversion in these direct calls. 1900 is a separate numeric rendering path fed by state at 200003B4, including mode fields; calls 16B8,176C,1C00,1C7C. It must be fully traced before excluding other negative display paths. Separate SPI buffers at 2000113A/48/56; CAN LCD records remain distinct. 1858 is a tail branch to 1DDC, not itself a temperature renderer. 1D80 handles two record buffers including AB special path. Physical destination not asserted.

This batch adds evidence only. Remaining display package: identify every state writer/reader of C2 and second numeric CD, 1900 mode formulas, exact CAN LCD output templates and distinction from SPI local display. Next steering package: fully decode ADC sampling/classification and qualification. No hardware transmission, flash or changes to Android.

## Correction (superseding table numbering)

See [ADC classifier and state machine](N12_ADC_KEY_STATE.md). Both pointer arrays have nine entries; selector4 is the MODE/PREV/NEXT table, selector10 has telephone/voice codes. 39 callback pointers (original count correct; table indexing corrected). Normal periodic calls use selectors4 and10. Previous eight-table numbering is historical and incorrect.
