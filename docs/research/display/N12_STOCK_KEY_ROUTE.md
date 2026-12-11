# N12 stock key routing and MODE gate

Source: original MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072. Decoded with recovered popcount/permutation. Locally disassembled excerpts 1240..12BF, 4360..43BF and 4740..4823 using clang ARMv7-M and llvm-objdump. Full original digest not recomputed in this batch. File offsets below, RAM addresses explicit.

## Existing CAN 470 source

Rechecked initialized CAN table at RAM 20000574: 470 entry points to 08005175 (file 29F4). [Prior 470 report](../can/RAISE_CAN_470_CLOCK.md) documents data[6] bits1..2 -> 0,30h,31h,08h (release, telephone-related raw codes, voice). At 2A0C B.W 127C; compare one byte at 200003CB versus 200003CC (1248), copy on change (1266), send ID12 length1 (129E..12A0). This does not provide MODE/PREV/NEXT. n12_key470 implements only this known source; minimum DLC7 for safe access, not measured DLC.

## Newly recovered alternate key routing

47B4..4818:
- 47B6 loads 200003D1 via literal 481C. Nonzero second argument stores first/second bytes at D1/D2; zero second argument clears both.
- 47C6..47D8 compares D1/D2 with D3/D4; unchanged pair returns. Second byte is opaque (do not infer repeat count).
- 47DA..47E4 derives 200003B4; reads +1B (CF) and +1C (D0). If CF=0 or D0!=0, use UART ID12 length1 (47FE..4804).
- Otherwise 47E6..47F8 derives TX record 200004A0, reads +0F (data[4]); current raw=11h sets bit3, suppresses UART. 47FA..4816 clears same bit on raw=0 with previous raw=11h. Other codes go to UART.
- 4808..4810 copies current pair to previous pair. This branch does not increment the local five-mode counter and contains no long-press timer.
- 437C..439E: if D2!=0, sets it to 2 and sends ID12 length2 from D1, then tail-branches 2DDC with r0=0; otherwise returns. Its role and caller are not established.

CF is set by CAN 401 handler 27E0, D0 by 433 handler 2808 (see [INFO mode control](RAISE_INFO_MODE_CONTROL.md) and [433 audit](../can/RAISE_CAN_433_43E_445.md)). This gives a concrete conditional alternative to normal MODE delivery, not proof it runs on the user's adapter.

## Reachability boundary

Decoded-image scan of halfword positions 0080..53BF for immediate BL/B.W and narrow unconditional B to 47B4,437C,127C found only 2A0C->127C. Scan for literal Thumb pointers to these exact entry addresses found none. RAM table has no entry for 47B4. Indirect calls, computed pointers, branches into other offsets and runtime paths remain possible. No active caller for alternate routing proven; no invented CAN source for MODE/PREV/NEXT. Earlier references to native steering CAN input being wholly unknown should distinguish already known 470 from the still unknown three buttons.

## Implementation and tests

n12_stock_key_route models the pair normalization, change detection, gate and control-byte mutation. It produces an abstract route enum, not a CAN/UART frame; caller must supply valid prior state and control pointer. Tested 256x256 raw pairs x 4x4 marker values x 3x3 gate values = 9437184 cases, plus explicit MODE transitions, 2560 CAN470 input/DLC combinations and null guards. Existing host gesture policy remains unchanged pending lifecycle hardening. ARM compile wrapper added. No physical traffic or firmware installation.

## Superseding callback evidence

See [indirect route audit](../recovery/N12_INDIRECT_KEY_DISPLAY.md): 39 initialized RAM records point to 47B4, accessed via 3D64/3DB8 from analog processing. Selector 5 table contains raw 11/12/13/14/15/16. Prior direct-branch scan was insufficient to find this route. Physical channel, classification and gate behavior require additional analysis.

[Corrected ADC source](../recovery/N12_ADC_KEY_STATE.md): selector4 (not5) MODE/PREV/NEXT table; selector10 telephone/voice. Nine tables, 43 callbacks. Midpoint classification and marker state machine recovered.
