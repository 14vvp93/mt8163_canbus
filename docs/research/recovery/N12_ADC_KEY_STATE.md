# N12 ADC classification and steering key state machine

Source original MZD-RZ-05-0113-N12, archived FW_DUMP job 145308428072. Reconstructed all 21916 bytes and initialized RAM (1524 bytes). Actually assembled and disassembled 3DF4..3F3B and 4680..47B3 locally with clang ARMv7-M and llvm-objdump. File offsets throughout. No full-file digest recomputation this pass; previous SHA256-gated inventory anchors the source. Other excerpts reviewed manually.

## Correction of prior table indexing

Both 3D64 dispatch and 46E4 classifier contain nine table pointers, not eight. At 3D64 the default literal is 3DD0, while selector 2 loads 3DD4. At 46E6 the default is 4790, selector 2 loads 4794. Both arrays are identical. The previous report shifted all explicit selectors by one.

| Selector | RAM offset | Comparator keys (decimal), excluding FFFF and zero terminator |
|---|---|---|
| default / 1 | 108 | 4096,1110,837,291 |
| 2 | 150 | same |
| 3 | 198 | same |
| 4 | 1E0 | 3422,2752,2176,1470,969,536,225 |
| 5 | 24C | 4096,1110,837,291 |
| 6 | 294 | same |
| 7 | 2DC | same |
| 8 | 324 | same |
| 10 | 36C | 3803,3188,2438,1426 |

Total 39 initialized callback pointers to 47B4 (seven ordinary tables x4, selector4 x7, selector10 x4). The earlier correction to 43 was an arithmetic mistake. Selector 10 raw codes 00,31,30,08. The leading FFFF record has no callback. Records are 12 bytes: comparator key u32, code byte at +4, callback Thumb pointer at +8.

At 101C..1048, when mode bit7 is clear, periodic path calls 3DF4 with r0=4 and then r0=10 (1036 and 103C). 3DF4 passes selector into 3FB8 (restore state) and 4564 (ADC conversion and classification). This establishes active software routing for these two selectors in normal mode. 4564 uses ADC peripheral base 40020800 and configures a conversion with selector argument, stores result at 20001108+4*selector-4 then tail-branches to 46E4. Physical ADC pin and electrical source are not established by this code alone.

## Exact comparator

46E4 selects table. 4728 loads invalid sentinel FFFF. 472C..473E scans descending keys, uses unsigned comparison sample >= floor((current+next)/2), returns current key, otherwise advances 12 bytes. Termination is key=0, code=0, pointer=0. 4742..4780 converts classified idle key to FFFF: selector 4 key3422, selector10 key3803, selectors1/2/3/5/6/7/8 key4096. Other selectors do not get special idle conversion. Sentinel-leading record and below-last threshold can also yield FFFF. The raw key is not a measured voltage.

Assuming a 12-bit ADC sample (0..4095), channel4 bins derived from literal keys and integer division:

| Sample inclusive | Classified key | Callback raw |
|---|---:|---|
| 3087–4095 | FFFF (idle) | none |
| 2464–3086 | 2752 | 16 |
| 1823–2463 | 2176 | 11 |
| 1219–1822 | 1470 | 12 |
| 752–1218 | 969 | 13 |
| 380–751 | 536 | 14 |
| 112–379 | 225 | 15 |
| 0–111 | FFFF (below table) | none |

These bins are exact for that sample domain, not proof of real-world voltage boundaries.

## State machine

Working state base 20000060: +4C countdown, +50 phase, +54 saved classified key, +58 current classified key. 3FB8 restores per-selector countdown/phase/key, decrementing nonzero countdown once on entry (manual halfword review); 3EC0 saves state per selector. State changes at 3DF4..3EBA independently disassembled:

- phase0: if current and saved are both FFFF, clear base word and return. If current is non-FFFF and equals saved, wait for countdown zero; then set phase1,countdown10,base word1 and dispatch saved/current key with marker1. Otherwise store current as saved, countdown5.
- phase1: on key change, reset phase/countdown/base word, dispatch previous key with marker0, store current. If unchanged and countdown zero, set phase2,countdown100 without dispatch.
- phase2: key change uses same release path. If unchanged and countdown zero, set phase3,countdown10,base word2, dispatch saved key with marker2.
- phase3: key change uses release path; unchanged and countdown zero sets countdown10 and dispatches marker2 again.
- unexpected phase resets phase only.

The 47B4 callback treats marker0 as release and retains raw/marker otherwise. MODE gate branch may suppress UART and manipulate 28F bit3 instead. This is distinct from the custom host long-press policy. Based on previously recovered 10-tick event, nominal per-selector sampling cadence is 10 ms in normal mode; countdown constants 5/10/100 imply approximately 50 ms/100 ms/1 s (not measured; exact boundary counting and coalesced events matter). 3FB8 decrement/store and ADC channel setup need fresh independent disassembly before implementation.

## Limits and next

No CAN ID for MODE/PREV/NEXT inferred. Active software ADC selectors 4 and 10 are established, not physical wiring or vehicle calibration. No firmware runtime changes. Next: finish 1900 numeric LCD mode formulas and all C2/CD state references; correct the global control-flow inventory with reviewed table edges separately. 
