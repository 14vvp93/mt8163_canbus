# Stock CAN LCD templates and writer boundary

Source: original MZD-RZ-05-0113-N12 UPG, archived FW_DUMP job 145308428072. Fresh reconstruction of all 21916 bytes, decoding with established popcount permutation and decompressing 1524 bytes of initialized RAM. Reviewed format-2 image inventory literal references and existing disassembly in RAISE_DISPLAY_TX_XREF.md. No fresh LLVM execution or full digest computation in this batch.

## Cold RAM templates

All addresses RAM-relative to 20000000. Records are 20 bytes; payload at +11, standard ID little-endian at +0.

| Offset | ID | Payload |
|---|---|---|
| 4A0 | 28F | 80 00 00 00 00 00 00 00 |
| 4B4 | 290 | C0 52 61 69 73 65 20 54 |
| 4C8 | 291 | 87 65 63 68 20 20 20 20 |
| 4DC | 292 | 00 00 00 20 00 00 00 00 |

**TX/RX distinction:** byte 8 of each record is 08; bytes 9 and 10 are zero. These are stock *TX* records, not the RX ABI. The actual bytes suggest length at +8. Do not reuse RX validation for TX. Payload starts +11, consistent with writer and transmission path. Exact TX metadata semantics require driver review.

Full records:
28F: 8f 02 00 00 00 00 00 00 08 00 00 80 00 00 00 00 00 00 00 00
290: 90 02 00 00 00 00 00 00 08 00 00 c0 52 61 69 73 65 20 54 00
291: 91 02 00 00 00 00 00 00 08 00 00 87 65 63 68 20 20 20 20 00
292: 92 02 00 00 00 00 00 00 08 00 00 00 00 00 00 20 00 00 00 00

## Reviewed references

Direct literal loads of 200004A0: 2E66,2EC2,2F24,2FFA,3056. Direct literal loads of 200004B4: 2E0E,2F6E,2FC8,4EAE,4EB2,4EC6,4ECC. No direct literal loads of 4C8/4DC in walked inventory; these records are derived from 4B4+20/+40. 2E0C UART00 clears text to spaces and copies host payload; 2F6C UART07 also copies up to 12 bytes into SPI text and saved text. 2E60 UART06/2FF4 UART26 modify 28F control bits, UART06 also controls INFO latch and mode. 4E90 schedules all four records, no temperature conversion there. 47B4 uses derived 28F pointer from 200003B4 and sets/clears data4 bit3 under the existing gate. No direct temperature writer established among these references.

The 2A0 handler uses 200003FC and 20001164; 433 uses 200003B4 and derives other fields, not the CAN LCD templates in the reviewed arithmetic. 1390 writes SPI indicators and calls 1570; 1900 uses separate SPI numeric modes. This supports distinct CAN text/control and SPI climate/numeric paths. It does not establish physical display wiring, or that no computed-pointer writes exist. In particular, UART83 starts at 20000436 and must be reviewed for derived addresses; other generic copy calls and indirect callbacks remain open. Do not conclude complete CAN writer closure from literal scan.

Next: resolve TX record ABI at 245C/5FC/874, inspect derived-pointer writes in UART83 and remaining indirect paths. No changes to application code, no traffic or hardware.

## Whole-image run 2

See [automated reference audit](../recovery/N12_FULL_ANALYSIS_RUN2.md). UART83 has 70 resolved settings accesses, no resolved LCD writes. Known 47B4 callback writer is a false negative of the analyzer, so no complete writer closure claimed. TX ABI independently documented in ../can/RAISE_CAN_TX_DRIVER.md.
