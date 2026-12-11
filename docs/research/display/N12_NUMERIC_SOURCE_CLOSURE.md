# N12 numeric display source closure

Source: original MZD-RZ-05-0113-N12 UPG, archive FW_DUMP job 145308428072. Reconstructed full byte stream using established popcount permutation. This pass manually reviewed decoded Thumb instructions at 276C..27DF, 3564..357B, 2808..2857, and 1900..1BF7, cross-referenced with prior LLVM listing evidence in RAISE_INFO_DISPLAY_MODES.md. No new LLVM execution or full digest recomputation in this batch. Addresses are file offsets; RAM state base S=200003B4.

## CAN 400 and UART 85 producer closure

CAN handler 276C uses S as base. Exact byte/halfword stores:
- 276C..2776: instruction 754A is STRB r2,[r1,#21], hence S+21=200003C9 receives d0&1. 2778..277A STRB r2,[r1,#20] stores d1 at C8.
- 277C..278C: STRH immediate 868A has offset52 and stores ((d2&63)<<8)|d3 at S+52=200003E8.
- 278E..279A: S+34=200003D6 receives ((d4&63)<<8)|d5.
- 279C..27A8: S+36=200003D8 receives ((d6&7)<<8)|d7.
- 27AA..27DE: copies and bitfield updates to adjacent output state; not required to identify numeric SPI inputs. No C2 or CD read here.

UART command 85 at 3564 loads d0 masked with 7F, compares against 24, accepts only values below24 into S+7=BB; loads d1 compares against60, accepts only values below60 into S+8=BC. Invalid individual fields preserve prior values. Thus mode0 is hour/minute, not temperature.

| 1900 page | Input address | Producer | Raw value |
|---|---|---|---|
| 0 | BB,BC | UART 85 | hours/minutes |
| 1 | E8 | CAN 400 | 14-bit d2:d3 |
| 2 | D6 | CAN 400 | 14-bit d4:d5 |
| 3 | D8 | CAN 400 | 11-bit d6:d7 |
| 4 | C8 | CAN 400 | d1; C9 unit selector |

Mode1/2 sentinel threshold 10000, mode3 threshold 2000, mode4 threshold253. Mode-specific physical quantities and scaling remain uncalibrated; public BK protocol evidence can suggest consumption/range/average speed but cannot prove exact units for this software variant.

## Temperature boundary

1900 loads only the numeric-page inputs above and display mode/status bytes S+5, S+13, S+21. No direct C2/CD load found in the recovered function. C2 remains the AMB source of 1390 -> 1570. This closes the hypothesis that 1900 itself is a second direct signed ambient renderer, not all possible indirect data paths or display-controller behavior.

The stock CAN LCD schedule at 4E90 emits the four initialized records (290,291,292,28F) from RAM around 200004A0..4DB. SPI segment buffers are separate. Need trace every writer to CAN records before assigning physical factory LCD responsibility. No new runtime implementation, speculative signed renderer remains disabled.

## Next

Audit exact CAN record templates and writers, complete ADC annotation corrections and global control-flow closure. No physical validation or loader image available.
