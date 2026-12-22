# Dropbox TEMP — CANBUS Mazda 3.xlsx (2026-12-22)

Source: TEMP/Полезное/CANBUS Mazda 3.xlsx, sheet Расшифровка запросов, extracted via Dropbox. 23 IDs. All descriptions below are source claims unless explicitly corroborated; not OEM specification. D0 is first byte, masks hexadecimal. Periods are source nominal values, not guaranteed on BK. Byte-pair endianness candidate big-endian; verify against physical readings.

| ID | ms | Source examples / interpretation |
|---|---:|---|
|023|200|40 constant|
|201|100|8000000080000000 panel off; 0000400000000080 panel on; D0:1 RPM unknown scale; D2:3 torque /100 Nm; D4:5 speed /100 km/h; D6 accelerator; D7 possible acceleration|
|265|50|8000 panel on; C000 right; A000 left; E000 hazard inferred only|
|285|100|000000 no key; 400000 key/ACC; 600000 ON|
|28F|250|80000000A0000003 LCD control; see masks below|
|290|250|C000000000000000 first seven characters|
|291|250|8500000000000000 source says characters 6–12; actual reviewed implementations use 87 header and different padding; verify segmentation|
|295|200|00000000000000 constant|
|2A0|200|00AA5000 ~1s on ACC/ON transitions; C2AA5680, C2AA5300, A2AA4300 climate|
|400|100|0008FFFE005E002D, 0009FFFE0061002D, 0010FFFE003A000B, 0040FFFE00440068; D0:1 average speed (source unit erroneous, scale unknown); D2:3 instantaneous consumption /10; D4:5 average consumption /10; D6:7 range km; FFFE/FFFF potential invalid sentinels|
|401|30|D0 00 BC, 04 time, 20 INFO after 00, 24 INFO after 04, 0C clock adjustment, 08 possible clock adjustment|
|420|100|3F00000042000000; D0 coolant raw-40 (source also questions oil); D1 distance 0.2m, wraps ~51m; D2 cumulative fuel unknown scale; D3 5F–64 or zero; D4 40/41/42; D5 00 off,10 panel on,90 engine on,30 transient,20 finish; D6 00 off,03 panel on,34/35/36/38/39 engine on; D7 FF off,0A panel on, possible throttle compensation|
|433|100|8001500100015000; D0 doors FL80 FR40 RL20 RR10 trunk08; D1 04/01; D2 cabin temperature; D3 handbrake01 reverse02 (ACC); D4 FF then 00; D5 05 off,01 panel on; D6 outside temperature; D7 00/01/81 possible windows|
|460|100|03C1000000000000 panel on only; D0 03; D1 E0 first 5s then 80/A0/C0/C1 once then 81/A1 until engine stops; A0 engine on; D2/D3 zero; D4 C0 first 6s and once after engine off otherwise zero; D5 unknown; D6/D7 zero|
|4F0|100|102412FFFFFF,1024233E0476 fixed, possible vehicle identifier|
|501|180|010100 cabin power; 110200 power present; 111200 power off once; 0C1200 radio+ACC; 0C0200 radio+ON|
|50C|300|0C0100 radio switch-on; 010200 transition once; 110200 radio on|
|511|180|110100 cabin power; 010200 key inserted; 011200 subsequent; 013200 power off; 011100 possible radio on|
|581|unknown|door open|
|583|unknown|panel/engine on|
|58C|unknown|possible radio on, after 50C 0C0100 then 010200|
|591|unknown|key inserted/panel on|
|593|unknown|same as 583|

## 28F masks
D0 80 constant,40 CD IN,20 MD IN,10 ST,08 Dolby,04 RPT,02 RDM,01 AF.
D1 80 PTY,40 TA,20 TP,10 AUTO-M, lower bits zero in source.
D3 20 colon between chars 3/4,10 apostrophe between 11/12,04 dot between 11/12,02 dot between 10/11,01 radio on; other bits zero.
D4 80 changes with controls (NOT proven DIS enable),20 base,10 CLOCK,08 INFO; remaining bits zero in source.
D7 10 H,08 M,04 12h/round minutes in clock adjust,02 24h,01 base.
Source bit numbering is one-based. D0 20 corroborated by actual rejected Raise MD IN experiment.

## 2A0 masks
D0 80 climate on,40 outside air,20 recirculation,10 AUTO,08 source zero,04 affects A/C,02 Celsius/outside temperature (ambiguous),01 climate versus outside display.
D1 set temperature raw hex to decimal, verify special values.
D2 80 separator dot,70? source bits 6/5/4 (masks 40/20/10) described as shifted number; 08 face arrow,04 glass heat,02 person,01 face arrow. Source descriptions ambiguous; do not treat as validated bitfield.
D3 80 downward arrow,40 maximum fan,20/10/08? source bits 6/5/4 actually masks 20/10/08 encode fan divisions; low three bits source zero. Source has overlapping/unclear numbering; verify with captures.
Correction: D2 source bits 7/6/5 correspond to 40/20/10; bit4=08. D3 source bits 6/5/4 correspond to 20/10/08.
433 source formula for both temperature channels raw/4+4, negative unknown. PJCAN static evidence suggests separate control bits D1.0 and D5.0; sign and scale not validated. See ../../../research/pjcan/CAPABILITIES.md.

## Integration and evidence
- Source code comparison: ../display/N12_DROPBOX_SUNREKAX_COMPARISON.md.
- Existing radio sequence reference: ../display/N12_RADIO_POWER_50C.md. XLSX descriptions closely match prior online table; independence and BK applicability unknown.
- Physical 50C trial: ../display/N12_BK_LCD_STARTUP_TRIAL.md: 44 frames, ~623ms, 501/511 closer to SimpleSoft, short INFO still no 401 transition. Do not repeat steady-state 50C trial as novel.
- ../display/N12_RAISE_OWNER_CAPTURE.md: exact four SimpleSoft 28F payloads already reproduced by Raise; clock works, BC fails; 400 constant on Raise vs changes on SimpleSoft reset. 401 source labels are hypotheses, not complete decoding.
- 58C and startup transitions are not established in owner logs; check archived raw captures and existing audit before proposing any new transmission. No sender attribution.
- 292 absent from XLSX but observed on both adapters; grouping already physically failed per marked cold-start document.
- 400 is a useful passive Android data source, but validity flags and scaling need validation. 201, 265, 285, 433, 420, 2A0 can expand passive decoding; no new decoder promoted from this reference alone.
- Other Dropbox files: send can.txl contains 285 600000, 400 0011001100550011, 201 0110400010990010, all 100ms; synthetic test data not vehicle measurements. SENDRENO.txl contains 58F 8002BBBBBBBBBBBB, 890043BBBBBBBBBB, 890044BBBBBBBBBB, disabled/period zero; likely unrelated, not used.
- CAN_arduino.docx describes Nano/STM32 versions and steering ADC; no additional DIS command identified. Hardware schematics and BIN analysis excluded by owner.
- Next: offline archived capture audit of first 401/28F/50C/501/511/58C and 400 changes; compare complete startup states, distinguish missing capture coverage from absent frames. No firmware changes or active CAN injection.
