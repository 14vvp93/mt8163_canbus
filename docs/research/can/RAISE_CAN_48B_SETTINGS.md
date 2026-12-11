# CAN 0x48B: complete settings-buffer mapping

Source MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072; flash base 0x08002780. File offsets throughout. Static analysis only.

## Recovery

Enumerated 128 masks for each of six missing blocks and constrained by input register r0, output base r3, branch destinations and register continuity. Selected decimal masks: 0x2AC0=31, 0x2B00=38, 0x2B40=28, 0x2B80=32, 0x2BC0=57, 0x2C00=53. Prior 0x2A80=25 and 0x2C40=28. Actually assembled candidate bytes and disassembled with clang --target=armv7m-none-eabi and llvm-objdump -d --triple=thumbv7m-none-eabi --adjust-vma=0x2a80 in local container. Full handler 0x2AA8–0x2C53 (428 bytes) is coherent, including all internal branches and balanced push/pop. Local masks only; no central recovery-map promotion.

Entry 0x2AA8 PUSH {r4,lr}; 0x2AAA loads r3 from literal 0x2C54 = 0x20001130, previously identified ten-byte UART 0x41 staging buffer, shared with CAN 0x482. No other memory destination or direct call in this handler.

## Field mapping

Let d[i] be CAN payload byte and b[i] existing settings buffer byte. Ranges inclusive, bit0 least significant. For every row except the explicitly retained flag, clear listed output bits first, and OR in mapped value (shifted to lowest output bit) when input is recognized. Unlisted input values leave cleared field zero. Other bits preserved.

| Code offset | Input | Output bits | Mapping input -> output field |
|---|---|---|---|
| 0x2AAC | (d[1] >> 4) & 7 | b[0] 5..7 | 0->5, 1->0, 2->1, 3->2, 4->3, 5->4 |
| 0x2AF0 | (d[1] >> 1) & 7 | b[3] 4..5 | 1->1, 2->0, 3->2, 4->3 |
| 0x2B22 | ((d[1]&1)<<1) + (d[2]>>7) | b[3] 6..7 | 1->1, 2->2 |
| 0x2B4C | (d[2]>>4)&7 | b[4] 5..7 | 1..5 -> value-1 |
| 0x2B88 | (d[2]>>2)&3 | b[2] bit7 | 2->1 |
| 0x2BA4 | d[2]&3 | b[5] bit7 | 2->1 |
| 0x2BC0 | d[3]>>5 | b[4] 2..4 | 1..5 -> value-1 |
| 0x2BDC | (d[3]>>3)&3 | b[7] bit0 | 1->0, 2->1; otherwise retain |
| 0x2BFC | (d[4]>>4)&7 | b[7] 4..6 | 1..5 -> value-1 |
| 0x2C1A | (d[4]>>2)&3 | b[7] bit7 | 2->1 |
| 0x2C34 | (d[5]>>3)&7 | b[8] 6..7 | 1..4 -> value-1 |

At 0x2C1A, r2 carries current b[7] from preceding operation (either cleared or merged), so clearing bit7 preserves other bits. At 0x2BDC, literal load also resolves to 0x20001130 and branch skips store on unmapped values. No reads of d[0], d[6], d[7] in recovered handler. No speed/RPM arithmetic or sensor-unit conversion.

## Downstream

Earlier recovered 0x1200 block mask77 sends 0x41 with ten-byte payload after comparison/copy from staging RAM. AutoCAN RZC_Old_MZD_Decoder identifies 0x41 as settings (see MAZDA_PROTOCOL_COMPARISON.md). Exact physical setting names for each field are not established by this pass. The reconstructed path is CAN 0x48B -> packed settings buffer -> UART 0x41; no new telemetry output demonstrated.

## Next

Prioritize CAN 0x2A0 temperature conversion and CAN 0x433 unresolved numeric fields rather than additional settings semantics. Actual vehicle traffic not captured. No firmware flashing, changes to original adapter firmware or MT8163 Tools.
