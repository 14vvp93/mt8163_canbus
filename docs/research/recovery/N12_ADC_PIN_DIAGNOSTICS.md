# N12 ADC physical pin candidates and service telemetry

Baseline 09599b3. Source: checked-in original encoded archival dump tools/reverse/evidence/n12-original-dump.txt (21916 bytes). Fresh reconstruction using the existing popcount/permutation algorithm, then local clang ARMv7-M assembly and llvm-objdump of exact selected byte ranges 02DE..04CF, 04D0..052B, 101C..104B, 3F3C..3FB7, 4564..45BB, 5004..5037 and 50EC..52BF. No new whole-image SHA computation; prior SHA-gated full inventory anchors the same archived source. Addresses below are file offsets.

## GPIO and ADC startup

5010 calls 04D0 from application initialization 5004. At 04F6..04F8 initializes a GPIO configuration structure using 3D00. At 04FC..050A pin mask 0008, mode word3, literal 0524=40010800 (GPIOA), call 3BAC. At 050E..051A pin mask 0002, mode word3, literal 0528=40010C00 (GPIOB), call 3BAC. Then 051E calls 0464 ADC setup. The 3D00 defaults set pull byte to zero. Mode3 is the analog-mode interpretation under the candidate N32 SDK; the 3BAC implementation also writes low two mode bits into PMODE and bypasses ordinary digital drive setup for mode3. Unlike a generic pinout guess, these exact two pin configurations precede ADC initialization.

Manufacturer [N32G435 datasheet V2.1, table 3-1, pages 34–35](https://www.nsingtech.com/uploads/Microcontrollers/N32G435xx_V2.5.0/2-Datasheet/EN_DS_N32G435_Series_Datasheet_V2.1.0.pdf) visually checked: ADC_IN4 = PA3 (LQFP48 pin13); ADC_IN10 = PB1 (LQFP48 pin19). This matches both GPIO masks and the actual channel arguments. N32G435 remains a reference candidate, not a positively identified Pocket Link N12 silicon. Physical continuity to the external 20-pin connector, analog components and actual voltage reference are not established. Do not energize or drive these nets based on this report.

0464 calls 0414 with ADC base 40020800 and a stack configuration: bytes0/1 zero, word4=000E0000, word8=0, byte12=1. 0414 merges control fields and regular sequence length one. Then 048C enables ADC via 03A8, 0490..049A waits for flag 0x20 in ADC+58, 049E initiates calibration helper 04B4 and 04A2..04AA waits via 03DC. Original waits are not bounded; new HAL must use explicit timeouts. No hardware register writes performed.

## Two distinct conversion paths

| Property | Normal keys | Service diagnostic |
|---|---|---|
| Entry | 4564 | 3F3C |
| Channels | 4 then 10 at 1034..103C | 4 then 10 at 51BC..51C4 |
| Regular rank | 1 | 1 |
| Sample-time selector | 5 | 7 |
| Start | 03C8 sets CTRL2 mask 00500000 | same |
| Completion | 03F8 polls status mask 02 | same |
| Clear | 02DE flags 02 then 10 | same |
| Read | 03F2 low16 of ADC+4C | same |
| Destination | per-channel raw word then classifier | diagnostic shared word and UART9A |

0324..037A independently confirms actual channel selection: channel4 modifies ADC+10 bits12..14 (3*4); channel10 modifies ADC+0C bits0..2. Rank1 writes ADC+34 low5 bits to channel number. Raw normal sample addresses are 20001114 (channel4) and 2000112C (channel10) from 45A0..45A6, base 20001108 + 4*channel - 4. These are two distinct ADC inputs, not CAN message indices. Normal path then branches to 46E4 classifier. Service path does not call classifier. No physical sampling time in microseconds claimed.

## UART 9A exact payload and sequencing

3F78..3F7E stores latest conversion in shared word 20000034. Buffer 20000C64, nine bytes:

| Offset (zero-based) | Meaning |
|---|---|
| 0 | 1 written on channel10 sample |
| 1,2 | channel10 conversion value, big endian |
| 3 | 1 written on channel4 sample |
| 4,5 | channel4 conversion value, big endian |
| 6,7,8 | unknown / not written by 3F3C |

Each channel call updates only its own triplet and immediately tail-calls DFC UART TX (3FA6). The service calls channel4 before channel10 (51BE,51C4), then sends a third snapshot at 5278 if execution reaches that branch. Therefore the first snapshot may contain the previous channel10 sample: flags are written as 1, not proven freshness or simultaneous acquisition. Do not decode trailing bytes as additional sensors. 9A is local ADC telemetry, not raw CAN forwarding.

Service route is not passive to invoke: 51DC onward conditionally reconfigures GPIO, 5282 emits 97, 5286 clears status, 529A queues a CAN record. Do not activate the service on a connected vehicle for this purpose.

## Capture boundary and next

Rechecked existing [public BK full capture audit](../can/RAISE_BK_FULL_PUBLIC_CAPTURE_AUDIT.md): 14,292 MS frames, no 470 in that 2005 capture and no steering-specific annotated session. It cannot resolve the target 2007 audio/telephone input wiring. No newly retrieved user live logs in this pass. Prior [PCB photo inspection](../hardware/RAISE_N12_PCB_PHOTO_AUDIT.md) establishes a 48-pin package but no trace continuity. Next map 20-pin connector nets to PA3/PB1 using existing board images or unpowered continuity, and review dual-channel 47B4 callback arbitration and 437C timed second-byte UART12 path. Keep ADC and CAN470 distinct and preserve physical uncertainty. No runtime changes, firmware installation, or hardware operations.
