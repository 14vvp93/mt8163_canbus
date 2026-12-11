# N12 HVAC indicator overlay

## Instruction evidence

Decoded bytes from original MZD-RZ-05-0113-N12.upg FW_DUMP job 145308428072, using the previously recovered whole-image permutation. Contiguous excerpts disassembled locally with clang --target=armv7m-none-eabi and llvm-objdump --triple=thumbv7m-none-eabi --adjust-vma=0x1390 / 0x254c. The relevant ranges are 1390..150F and 254C..26FD; source offsets are file offsets. No full image digest recomputed.

The stock 2A0 handler updates A[1] at RAM 200003FD. 2552..25BA maps input byte0 bits 6,4,2 to A[1] bits 7,2,0. 2628..2696 maps airflow code ((d[2]&5)<<4)|((d[3]>>4)&8) to A[1] bits 3/4/6: 10->08,18->18,08->10,48->50,40->40 (hex). Other codes preserve that field. A[1] bits 1 and 5 are not set here and must be retained. A[2] low nibble is max(0, ((d[3]>>3)&15)-1) from 25CA..25FE.

## Indicator ownership

Destination base 20001156 (14-byte buffer), zero-based bytes/bits.

| Source | Destination | Instruction range |
| --- | --- | --- |
| fan > 0 | 9.1,9.2 | 13CC..13D6,1476..147A |
| fan >= 2,3,4,5,6,7 | 9.3,9.4,8.0,8.2,13.3,11.1 | 13D8..1432 |
| fan > 0 and A[1].0 | 8.3,6.2 | 1434..1452 |
| fan > 0 and A[1].2 | 7.4 | 1454..1460 |
| A[1].1 when fan > 0 | 8.4 | 1462..1472 |
| constant 1 | 7.0,12.0 | 14B4..14BA,14DC..14E4 |
| A[1].7 / inverse | 7.2 / 7.3 | 14BC..14D6 |
| A[1].6 | 12.1 | 14DA..14F4 |
| A[1].4 | 12.2 | 14F6..1500 |
| A[1].3 | 13.2 | 1502..150A |

Fan=0 clears the fan segments and associated flags but intentionally preserves 8.4 (1476..1488). The unconditional tail after the temperature call still executes. Temperature/AMB bits are separate, so the two explicit overlays commute.

n12_lcd_climate_status requires a qualified fresh 2A0 DLC4 and caller-owned prior A[1]. It updates that state and indicator bytes only. No assumptions about the physical symbol labels (A/C, AUTO, defrost etc.), no synthetic reset of retained bits, no CAN transmission, no automatic overlay into scheduler. Invalid inputs leave both state and snapshot unchanged. Missing ambient data does not prevent independent flag updates.

Tests: 524288 state transitions (256 previous values x 256 input flag bytes x 8 airflow codes); 1048576 indicator combinations (256 A[1] x 16 fan x 256 initial patterns), per-bit oracle, invalid-input and overlay commutation tests. Cortex-M4 wrapper includes the new helper. No hardware validation.
