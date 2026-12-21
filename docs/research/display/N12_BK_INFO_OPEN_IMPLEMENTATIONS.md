# BK INFO: independent Arduino and STM32 implementations

2026-12-21. Follow-up after failed Raise V0113 field test (TripComputer entry, media suppression, MODE exit and timeout work, but no native page advance with ignition ON). Owner requested deeper public source search; SimpleSoft extraction is deferred. No firmware change or hardware operation in this batch.

## 1. MANYA — new, specifically relevant source

https://github.com/porodzinskiy/manya-arduino-sketch (Arduino Nano + MCP2515, Mazda 3 BK).
Read actual [manya_v1.ino](https://github.com/porodzinskiy/manya-arduino-sketch/blob/main/manya_v1.ino): lines 36–39 (period), 94–104 (payloads), 299–343 (wheel routing), 676–756 (complete TX state machine). No separate on-car verification retrieved.

Standard CAN 125 kbit/s; 28F DLC8. Byte index D4 = fifth byte.
| State | Payload |
|---|---|
| Normal GUI (no icons) | 80 00 00 00 20 00 00 00 |
| INFO high | 80 00 00 00 A8 00 00 00 |
| INFO release | 80 00 00 00 A0 00 00 00 |

CAN_period=250 ms; in trip menu NEXT sets change flag, PREV sets reset flag. On change, next TX cycle emits one A8 then one A0 at the following cycle; subsequent normal menu redraw returns to 20. On reset, four successive A8 frames then A0 (nominal 1000 ms high). No CAN RX / 401 dependency in this TX control path. Runtime writes 290,291,28F in that order, same cadence. 290 C0/291 85 layout uses overlapping text (chars 6–7 overlap); separate concern, not a reason to replace working Raise C0/87 layout. INFO pulse preserves menu text independently. Seek mapping comments indicate NEXT/previous respectively; unrelated DMX/audio control is not relevant.

This is stronger evidence for using D4 bit80 **during the complete INFO high/release pair**, not setting A0 forever or calling bit80 a universal DIS enable. User-supplied AVR report (research/avr/ANALYSIS.md) also used neutral A0 and INFO A8, with additional D0 difference; MANYA holds D0=80 identically in both frames. Toronto stock capture documents bit80 as also associated with text changes; applicability to owner's car remains unproven.

## 2. chencaidy — independent STM32F072 Mazda BK CANBOX

Found new public repository https://github.com/chencaidy/mazda_bk_canbox (main tree 9054d35b45a78db61dfa60a9089b0acea4b083b4). No README or field validation found. Read actual Core/Src/main.c, Core/Inc/mazda_can_protocol.h, Core/Inc/raise_uart_protocol.h, Core/Src/raise.c. Source is STM32F072C8 HAL, not stock RZ-MZD05 firmware; do not install/copy entire project.

- [CAN struct](https://github.com/chencaidy/mazda_bk_canbox/blob/main/Core/Inc/mazda_can_protocol.h): D0 bit7 enable, D4 bit5 trip_computer, D4 bit3 button_info, D4 bit4 button_clock. Expected GCC little-endian bitfield serialization: neutral 80 00 00 00 20 00 00 00, INFO 80 00 00 00 28 00 00 00. Derived from source, not compiler output or CAN capture.
- [main.c](https://github.com/chencaidy/mazda_bk_canbox/blob/main/Core/Src/main.c): mazda_send_lcd1 sets enable and trip_computer on each call, includes btnInfo, sends standard 28F DLC8 via HAL CAN. UART Raise 06 input key_info (payload1 bit7) or key_hour (payload0 bit6) sets btnInfo and immediately transmits 28F; zero payload clears button flags and immediately transmits release.
- Analog MODE sets btnInfo until key release. Periodic TIM6 also sends 2A0,28F,290,291 at 100 timer ticks (~102 ms from 48 MHz / (48+1) / 1000 ARR). CAN configured 125 kbit/s. Only RX processing is 433 for A/C state, no 401 gate. 290/291 C0/85 layout.
- Source contains unrelated experimental TEST/HVAC mutations, no proven fault handling, periodic ADC path may miss very short holds and UART parser is imperfect. Do not copy those. Key insight is immediate press and release on UART path and no required 401 acknowledgement in this implementation.

## 3. Reopened NRoach/subnebula full source

https://github.com/subnebula/Mazda3-BK-Trip-Computer-V2/tree/master/canscan.
Read canscan.h (5 ms timer, REDRAW_PERIOD=20 => nominal 100 ms), canscan.ino (timer marks redraw), mazda3BK.ino (builds fresh D4=20 every redraw; serial S or physical initial press sets 28 for only one redraw, next redraw is 20, no 401 wait). Sends 28F,290,291; 291 87. No device-specific gate in source. Same lineage as NRoach, not an independent hardware report. NRoach 2006 writes https://blog.nroach44.id.au/dis-on-a-mazda3-bks2.html that falling edge is required. Earlier V1 project renders locally on separate LCD; not native INFO.

## 4. Other leads

- Polish 2007 BK Arduino project: https://www.mazdaspeed.pl/forum/viewtopic.php?f=28&t=200744 (actual trip-control prototype report, no source on page); 2008 BK thread https://www.mazdaspeed.pl/forum/viewtopic.php?f=28&t=209254 links Ant0xaNSK implementation https://www.drive2.ru/l/464985667483468677/ — direct source inaccessible in web tool, not verified.
- PJCAN firmware files actually listed in https://github.com/PJ82RU/pjcan41-app/tree/main/docs/firmware; version.json lists 4.1.7.243 plus 4.0.x variants. PJCAN older source src/api/canbus.ts and src/models/pjcan/update/Update.ts passes firmware bytes and encryption/IV flags to adapter; manifest contains IV, older filename .enc. Actual protected images were not decrypted or disassembled; web application API identifies LCD INFO action 10, not CAN ID 10. No plaintext MCU source found.
- GitHub repo-name search also found steering/cluster simulators and unrelated CAN sniffers; no evidence of native INFO on those. No duplication of prior AVR analysis.

## 5. Comparison with installed Raise trial

Reopened v0113_key_target.c, v0113_key_tx.h, v0113_key_control.h, v0113_key_overlay.h, test_v0113_target.c and N12_INFO_FIELD_FAILURE.md. Current trial preserves all stock fields and forces D4 mask20 during local mode, mask08 during pulse; on original low template this means 20/28/20, bit80 stays whatever stock has. 200-tick short, 1500-tick long, 200-tick gap after first successful neutral enqueue; pulse duration starts at first successful high enqueue, not bus ACK. Target checks CF + fresh401 + exact 20-byte record, stock-high conflict. Stock LCD period nominal 100 ms, not measured physically. Owner reported TripComputer display and menu working; absolute physical high/low delivery still unknown.

| Source | Normal | Press/release | Nominal duration / period | Qualification |
|---|---|---|---|---|
| Raise functional trial (cold base) | 20 in mode | 28/20 | 200 ms / 100 ms | CF + fresh 401 |
| MANYA | 20 | A8/A0 | 1 frame / 250 ms | no 401 |
| User AVR | A0 | A8/A0 | physical hold / 251 ms | no demonstrated 401 |
| NRoach / subnebula | 20 | 28/20 | 1 frame / 100 ms | no 401 |
| STM32 chencaidy | 20 | 28/20 | direct UART edges, periodic ~102 ms | no 401 |

The newly located MANYA source is the clearest new differential: a specific A8/A0 pair, maintaining all other bytes and periodically returning to 20. The STM32 source is evidence against treating 401 as inherently required by native INFO, but does not justify removing Raise's safety qualifier blindly. The same ID/bit are consistent across all candidates; not enough to identify cause of owner's failed trial.

Priority for a separately authorized next trial: keep known-working entry/exit, text and media suppression; introduce a bounded candidate A8/A0 only for the INFO high/release phase (return to current normal mode baseline afterward). First isolate bit80/pair difference without simultaneously changing scheduler, unrelated bytes, reset policy or gates. Check software enqueue high and low separately, preserve stock ownership, stop/release safely. Then compare one-frame 250-ms source timing vs existing 100-ms scheduling via offline models before hardware test. If physical CAN still not confirmed, bounded passive capture/telemetry. No fabricated 401, no broad CAN injection, no mixed source firmware.
