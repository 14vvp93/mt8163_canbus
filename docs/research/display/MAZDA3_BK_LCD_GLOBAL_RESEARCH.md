# Mazda3 BK facelift: information display and global CAN evidence

Target: European 2007 5-door, ZJ-VE 1.4, manual, automatic HVAC; Raise RZ-MZD05. Research-only, 2026-12-21. Supplement to [consolidated HS/MS field and formula catalog](../can/MAZDA3_BK_2007_CAN_REFERENCE.md). D0/B0 = first byte, bit0 = LSB. Hex unless stated. Three different layers: vehicle MS-CAN, adapter UART, and the adapter's separate SPI LCD model. Never substitute one for another.

## 1. Critical correction to owner's INFO experiment

[Official Mazda 2007 owner's manual](https://www.mazdausa.com/siteassets/global-resources/vehicle-resources/owner-manuals/2007/mazda3/2007-mazda3-owners-manual.pdf), pp. 6-55–6-60; [2007 hatchback edition 3, pp. 239–240](https://www.carmanualsonline.info/mazda-model-3-hatchback-2007-owner-s-manual-in-english/24). On a DIS-equipped car INFO replaces SET for clock adjustment and reset. In clock mode, a hold of 1.5 s or longer rounds to the nearest hour on release and resets seconds. Short INFO changes to DIS and advances pages when ignition is ON (ACC is insufficient per manual). CLOCK returns from DIS to time. Long INFO in average consumption/average speed clears their data.

Owner observation from [AVR comparison and APK tests](../../../research/avr/ANALYSIS.md): UART 06 payload 00 80 failed to advance the page on the short trials but 2000 ms rounded the clock. This is **positive functional evidence consistent with actual INFO/SET**, not evidence it was CLOCK. It does not prove the entire wire frame, correct short-pulse delivery, or why DIS did not change. 06 02 80 caused MD IN (D0 mask20); no page movement, no independent INFO meaning for that icon. Do not use it. The previous blanket rejection of 06 00 80 is superseded by the OEM behavior. Preserve actual owner results. No new app/firmware, live injection or repeat long-clock test in this batch.

## 2. New independent INFO capture and text semantics

[Toronto Mazda3 forum raw capture, thread 36959](https://www.torontomazda3.ca/forum/showthread.php?36959-Trip-Computer-w-Aftermarket-Deck-%28Any-Mazda-techs-out-there-%29=&p=488586&s=babcf3d9106aa10cf83c684c6300d207&viewfull=1): search-indexed content accessible; direct page open failed; precise year/trim not recoverable from excerpt. Author describes sniffing the stock HU. These are source observations, not commands to transmit.

| Context | ID | Data |
|---|---|---|
| Radio off/AM or audio adjustment | 28F | C0 00 00 00 20 00 00 03 |
| Same group, alternate text state | 28F | C0 00 00 00 A0 00 00 03 |
| FM or AUX | 28F | C1 00 00 00 20 00 00 03 |
| Untuned station or station prefix | 28F | C1 00 00 22 20 00 00 03 (or D1 in first byte) |
| CD playback | 28F | C1 00 00 18 20 00 00 03 |
| CD + INFO | 28F | C1 00 00 18 28 00 00 03 |
| CD + CLOCK | 28F | C1 00 00 18 30 00 00 03 (or B0 in D4) |

Independent [YeYuS 2005 2.0 Bose captures, 2011 comments](https://www.madox.net/blog/projects/mazda-can-bus/comment-page-1/) confirm D4 masks 08/10 and a generic event change at 80; D3 raw 00,22,18 observed in FM1/FM2/external-or-CD contexts. D3 is NOT a universally proven media-source enum; these values are also punctuation flags and depend on displayed text. Madox's 2006 FL saw no individual steering-button CAN changes beyond radio display changes. Chema observed a common changing bit with audio operations, not distinct VOL+/VOL- events and no track change event in AUX. No separate physical MODE/PREV/NEXT CAN ID established.

Toronto observed D4 mask80 toggled/stayed at each display-content change; a changing bit also in DLC1 401. Handshake speculation only. Clock replay while the stock HU was present failed; simultaneous writers are a plausible cause, not proof. This **contradicts treating D4 bit7 as simply the DIS-enabled Boolean**. The 2006 NRoach DIS-on sequence (20 -> A0 followed by text and beep) remains an observation; no proof A0 alone enables DIS. AVR neutral A0, INFO A8, CLOCK B0 are statically reconstructed; source first byte also differs. Target preserve other bits, text state and release; do not guess control from whole constant byte values.

| D4 mask | Supported meaning / boundary |
|---|---|
| 08 | INFO / SET button (Toronto, YeYuS, NRoach, AVR, stock writer) |
| 10 | CLOCK button (same source convergence) |
| 20 | Common baseline in stock HU reports; absent from Raise cold template and some observed vehicles |
| 80 | Toggle/event or text-generation state; DIS activation correlation only, exact handshake unknown |
| 02 | All-segment test in BL and Mazda6 project; not independently verified as BK bit |
| 01 | Telephone symbol in Mazda6 project only |
| remaining | Unknown; preserve |

D0 mask20 = MD IN physically observed by owner. BL/Mazda6 comparison only for other masks: D0 40 CD/DISC IN, 10 ST, 08 Dolby (BL), 04 RPT, 02 RDM, 01 AF; D1 80 PTY, 40 TA, 20 TP, 10 AUTO-M; D3 20 colon, 10 apostrophe, 04/02 decimal positions (BL), 01 radio-on candidate. Mazda6 D7 20 CAT,40 music symbol. Do not mix cross-model bit maps with target qualification. D0 80 commonly set. D7 bit4/2 side effects of Raise UART06 control are not verified on BK; raw Toronto D7=03, NRoach/AVR=00.

## 3. Text and display ownership

- 290: header C0, first seven ASCII chars; 291: header 87, chars 8–12, two padding bytes (normally 20). Stock Raise templates directly support 7+5; [Habr author comments with real Mazda5 AUX bytes](https://habr.com/en/users/avstepanov/comments/page7/) independently show C0 plus AUX/spaces, followed by 87 plus spaces. [2006 BKs2 source](https://blog.nroach44.id.au/dis-on-a-mazda3-bks2.html) and 2007 Polish project support the 12-char layout.
- Alternate 2008 Mazda3 CE 1.6i report in [Madox comments](https://www.madox.net/blog/projects/mazda-can-bus/comment-page-1/) uses 5+7 with header 85. BL sheet uses 85 with text overlap. Offset/index interpretation is a candidate, not established invariant. Keep C0/87 7+5 as current Raise convention. Do not assume all 14 bytes visible.
- Gabriel Radulescu (2009): text alone ignored without 28F; reported 28F D1 00 00 00 80 00 00 01 and 150 ms refresh suggestion. [Avstepanov's 2015 Mazda5 installation and Mazda3 display bench](https://habr.com/ru/articles/253237/) independently required control+text frames; observed about 150 ms HU refresh, text tearing when two sources competed, eliminated conflict by selecting one owner. Firmware was not published (hardware design only). No need to reproduce wiring modification.
- [Raise template evidence](N12_CAN_LCD_TEMPLATES.md): cold 28F D0=80, D4=00. 290 C0, 291 87, four-frame scheduler also emits **292** (stock template 00 00 00 20 00 00 00 00). Nominal 100-tick stock CAN LCD cycle. 292 is a genuine adapter TX ID, not yet a documented periodic OEM BK frame. [Related Mazda6 project](https://github.com/razziedazzel/mazda6-canbox-firmware/blob/main/docs/PROTOCOL.md) reports 292 with 20 at D4 instead of D3, plus 290/291/28F at 100 ms; its vehicle requires four frames, but this is not BK proof. Do not overwrite stock 292.
- [User AVR](../../../research/avr/ANALYSIS.md) sends 290/291/28F at approximately 251 ms. BL sheet 250 ms. Cadence differs by source; use measured target/stock lifecycle, not a single universal delay.
- 401 DLC1: gate/feedback, source meaning ranges from beep to display status; use receive-only correlation. No definitive BK state enum. BL and Mazda6 enum values are comparison only.
- Actual stock 06 handler D0 icon versus D4 INFO gate: payload0 bit6 sets D4 mask08 and D7 mask10, payload1 bit7 conditionally controls D4 mask08 under seen401 gate. Payload0 bit1 only contributes MD IN. 26 handler shares control bits but has different path; no new command qualification.

## 4. Trip computer and climate data

400 periodic MS-CAN, eight bytes. U(i,j)=256*B[i]+B[j]. Existing BK source and stock arithmetic: current fuel usage U(2,3)/10 L/100km, average U(4,5)/10 L/100km, remaining distance U(6,7) km, avg speed B1 candidate (stock) vs U(0,1) (external code); B0 may carry units/flags. Do not include B0 in speed until qualified. FFFE invalid candidate. 401 is display feedback, not a source for consumption. From Mazda's 2007 owner manual, **view** update period is independent of CAN period:

| LCD mode | Physical quantity / formula | Display cadence |
|---|---|---|
| CONSUM CUR | 100 * fuel used L / distance km over recent interval | 2 s; below about 5 km/h shows dashes |
| CONSUM AV | 100 * cumulative fuel L / cumulative distance km | 60 s; reset blanks about 60 s |
| REMNG | 100 * fuel remaining L / average consumption L/100km (approximation; factory smoothing/reserves unknown) | 60 s; refueling change threshold approx. 20 L |
| AV | cumulative distance km / elapsed h | 10 s; reset blanks initially |

Manual confirms these quantities; formulas are dimensional interpretations, not exact firmware internals. US mpg=235.214583/L-per-100km; Imperial mpg=282.480936/L-per-100km; never confuse gallons. No fuel-delta scale change without calibration. 201 RPM/speed and 420 cumulative fuel-count candidates remain in CAN reference. Positive normal setpoint 2A0: t=10*(B1>>4)+(B1&15), plus 0.5 when (B2&38) nonzero; stock raw=FE if (B3&78)==0, otherwise twice setpoint. AMB selector B0&02. 433 outside temperature stock candidate C2=(((B5&3)*64)+(B6>>2)+40)&255; display raw=(2*C2-200)&255. Signed actual calibration pending. Other HVAC icons unresolved; automatic HVAC provides direct source of status. Owner manual requires ignition ON for AMB; AMB switches outside vs setpoint. 295 remains ambiguous clutch/defrost, no binding change.

### Sibling Mazda5 CR evidence, not BK additions

Avstepanov reports 38A required for his trip display, 3BA HVAC, 400 trip, 201 speed/RPM. [Polish Mazda5 capture](https://www.mazdaspeed.pl/forum/viewtopic.php?f=28&p=3404197&t=209254) reports 39F B0 bits7..3 doors/hatch, bit0 lock, B1 bit7 alarm armed. These IDs must not replace the known BK 433/2A0 map. Useful passive watchlist 38A/3BA/39F only; not observed in target; no new runtime handlers.

## 5. Factory topology, illumination, and diagnostics

[Mazda Motor Europe 2006 FL-005 Training Manual](https://pliki.elektroda.pl/1059664,mazda3_fl_english.html) pp. 09-38–09-42 and product-change appendix explicitly documents relocation of the information display from audio connection to MS-CAN at the March 2005 production change (VIN ranges and diesel exceptions listed). BK facelift has independent LCD, audio, HVAC, PJB, SAS and instrument cluster on MS-CAN; cluster publishes trip data to LCD. Distinguish earlier [B3E094055430T04 manual chart](https://www.mazdaspeedguide.com/i/manuals/mazda3/mazda3/b3e094055430t04) which shows audio rather than separate LCD as DIS consumer; not a facelift wiring contradiction. Do not use retractable navigation LCD pinout for small segment LCD.

[Facelift workshop information-display I/O check](https://diagnostdata.com/mazda/3/bk-facelift-2006-2009/remont/gauges-instrument-panels/instrumentationdriver-info/other/):
- 01 CAN condition, U2516 communication failure.
- 02 peer health: ACU (audio) U0184, EATC (climate) U0164, HEC (cluster) U0181. Normal OK + peer name; None ACU/EATC for uninstalled equipment.
- 03 full LCD segment/dot check.
- 04 TNS relay on/off: LCD terminal C is physical battery voltage when TNS on, <=1V off, per workshop test. Thus dimming/light input is at least partly hardwired; no proof of CAN brightness command. No live pin test requested. Separate cluster dimmer test 55.
- [OEM audio assist inspection](https://www.mazdaspeedguide.com/i/manuals/mazda3/mazda3/b3e090266900w26) describes LCD test via POWER + upper SEEK approx 1 s, button beep test via POWER + CLOCK. Stock radio only; not an aftermarket input instruction. No confirmed entry procedure for the separate LCD I/O check without original radio.
- [Polish 2007/2008 BK unit reports](https://www.mazdaspeed.pl/forum/viewtopic.php?p=3232739): cluster test menu 60d15, option A for metric fuel units in supported vehicles; actual menu availability varies. No configuration change proposed. Not the same as CAN ID.

### Steering wheel (physical resistor ladder)

[European manual B3E092000148W02](https://www.jdmfsm.info/Auto/Japan/Mazda/Mazda3/BK%20Mazda3%20Mazdaspeed3%20%282004-2007%29/Mazda3%20BK%20Workshop%20Manual%20HTML%20Europe/esicont/en/srvc/html/B3E092000148W02.html) corroborated by [facelift service mirror](https://diagnostdata.com/mazda/3/bk-facelift-2006-2009/remont/entertainment-systems/entertainment-system/other/): VOL- 51–56 ohm, VOL+ 140–154, AUTO SCAN 286–315, PRESET 534–589, MODE 985–1080, MUTE 1940–2130, released 4800–5290. These are OEM resistor specifications, not adapter ADC voltages. Model/trim key nomenclature may differ. Together with Madox observation, explains why a new unique CAN ID may not exist and why ADC path in stock Raise is relevant. Keep existing analog input and 47B4 route research; no airbag/steering disassembly.

## 6. Additional global CAN/diagnostic source findings

- Madox comments JasonP US 2008.5 Mazdaspeed3: HS 4EA B0=00 off,80 on for cruise. Different from 2007 Australian 4EC B0&80. Both are candidate per trim; do not merge. YeYuS 2005 2.0 confirms 20F B0–1 brake pressure word, 205 B2&40 brake switch; mentions 228 clutch/neutral without positions; field still unresolved. His SourceForge [Mazcan r16](https://sourceforge.net/p/mazcanproject/code/HEAD/tree/trunk/) contains canserver/common directories, no visible DBC or vehicle field-map file. 2008 MS3 spreadsheet link inaccessible, [Torque forum excerpt](https://torque-bhp.com/community/main-forum/odometer-reading/) repeats 4F2 bytes1–2 odometer km, does not resolve B0. No new scale asserted.
- [m3scan original 2012 page](https://m3scan.narod.ru/) reviewed; 50 named PIDs, including basic OBD data and Mazda-specific fan duty, requested RPM, generator desired and actual voltage, IAT/ECT/TP/MAF/oxygen sensor voltages, intake manifold commands and valve timing, automatic transmission data. No numeric enhanced IDs/formulas listed on page; ZIP contents not inspected. Do not present these as broadcast CAN IDs.
- [Silverchris Mazda3 CAN](https://github.com/silverchris/Mazda3_Canbus_Messages) Skyactiv KCD, [majbthrd MazdaCANbus](https://github.com/majbthrd/MazdaCANbus) RX8/Skyactiv, [noriah](https://github.com/noriah/mazda-can-scripts) explicitly 2010: not target maps. Russian text mirror based on BL sheet is not an independent full BK decoder. Chinese/Japanese/German/Polish/Russian/English queries did not uncover a complete verified ZJ 2007 DBC.
- Full corpus in CAN reference still includes 19 MS identifiers, 31 HS identifiers plus 10 additional stock receive candidates, separate 292 TX and sibling candidates above; counts are catalog coverage not a claim all IDs occur on target.

## 7. Next evidence, not another blind APK test

1. Mark prior 2000-ms result as INFO-consistent, not CLOCK. Short page switching requires ignition ON and valid DIS. SimpleSoft working in owner car establishes DIS support in that configuration, not equivalent Raise state.
2. Prioritize passive simultaneous 28F,290,291,292,400,401,285,433,2A0 timing at stock Raise baseline, and known-working SimpleSoft if available. Compare short press/release, gate freshness, D4 toggle, 401 reply and display page; preserve other fields and verify duration on CAN. Existing UART short failure cannot distinguish no high frame, missing falling edge, stale gate, ignition state or other display logic. No live work performed.
3. Only after qualification: choose one explicit test 06 00 80 candidate short interval with release under ON, avoid long holds, avoid D0 mask20; user approval before building/testing. Existing 200-tick model is candidate only; physical timing unmeasured. If no page advancement, inspect actual adapter serialization rather than guessing new icon masks.
4. Complete raw capture and independent physical reference for missing body/HVAC signals, not additional duplicate broad searches. Exact target ABS/steering/fuel/ambient calibration unresolved. No changes to firmware/APK or CAN transmission.
