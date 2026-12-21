# Mazda 3 BK facelift CAN reference (2007 target)

Target: European 2007 hatchback, ZJ-VE 1.4 gasoline, MTX, automatic climate. Updated 2026-12-21. This is an evidence catalog, not a factory DBC or a transmit specification. No target-specific full capture exists; even 2007 source trim/market differs. Do not mix HS-CAN, MS-CAN, diagnostic PIDs, or Raise UART commands.

## Sources and evidence grading

- **M**: [Madox 2006 facelift CAN map](https://www.madox.net/blog/projects/mazda-can-bus/) and [vehicle provenance](https://www.madox.net/blog/2008/11/17/reverse-engineering-the-mazda-can-bus-part-1/). Full table opened in this pass; speculative labels remain speculative.
- **S**: [2006 owner MS-CAN report and decoder screenshot](https://support.starline.ru/communities/10/topics/127122-mazda-3-2006); prior screenshot interpretation in [capture evidence](RAISE_BK_PUBLIC_CAPTURE_EVIDENCE.md).
- **C**: [2005 manual hatchback raw capture](https://she-devel.com/Mazda3_Controller_Area_Network_Experimentation.html), previous exhaustive [43,311-frame audit](RAISE_BK_FULL_PUBLIC_CAPTURE_AUDIT.md). No new download needed.
- **T**: [2006 BKs2 DIS experiment](https://blog.nroach44.id.au/dis-on-a-mazda3-bks2.html), [trip-computer code](https://github.com/subnebula/Mazda3-BK-Trip-Computer-V2/blob/master/canscan/mazda3BK.ino) (blob 96efb641b22ab7adecabd5bf48c8afda80bb6cb3), [2007 BK 1.6 diesel display project](https://www.mazdaspeed.pl/forum/viewtopic.php?f=28&t=200744). The fork is not fully independent of M.
- **J**: **new** [2007 Mazda3 real HS-CAN observations](https://moral.net.au/writing/2017/12/18/canbus_car_game_controller/#designing-a-joystick) and [implementation](https://github.com/moralrecordings/elm327_joystick). Automatic, no claim of same powertrain or LHD. Source reverses the OBD pin labels in prose; use OEM/AiM pinout instead. Exact raw changes support driver door, high beam, pedal, brake, cruise, and steering.
- **A**: **new** [AiM Mazda 3 2004–2009 CAN_J68C connection guide](https://support.aimshop.com/downloads/stockEcu/car/mazda/Mazda3_2004-2009_104_eng.pdf) + same-named [AiM XML configuration mirror](https://github.com/billyjack2/CAN-DBC-Collection/blob/main/MAZDA/CAN_J68C/can1v2.xml) (blob dfa0acedc90ab5bf3ef0210b0b156d03c04e2c29, driver 02.00.01, verdate 20181002; 39 channels) and [converted DBC](https://github.com/billyjack2/CAN-DBC-Collection/blob/main/MAZDA/CAN_J68C/can1v2.dbc) (blob 92a2d2f3a49143dc27417b34f3cc50d0af922720). Guide explicitly uses HS pins 6/14 and warns some channels are model-specific. Mirror provenance is not independently authenticated. The converted DBC is **not ready to use**: multi-byte signals are defined @1 with LSB positions from the XML; 082,090,4B0 have DLC9 even though classic CAN allows 8. Reinterpret CFlg=0 packed fields as big-endian with sBit denoting least significant bit location, consistent with M/J and wheel speed positions; this is a cross-source inference, not a proven universal AiM XML spec. Review before importing. No redistribution of external source files.
- **O**: [2007 factory CAN signal direction chart](https://www.mazdaspeedguide.com/i/manuals/mazda3/mazda3/b3e094055430t04), [ZJ/Z6 diagnostic named parameters](https://www.mazdaspeedguide.com/i/manuals/mazda3/mazda3/b3e010200102t11). Signal existence/direction only, not frame offsets.
- **R**: prior stock Raise V0113 instruction audits in this directory and [LCD climate mapping](../display/N12_CLIMATE_SOURCE.md). Static support is not proof that a frame appears in the target car.
- **BL**: [second-generation MS-CAN sheet](https://docs.google.com/spreadsheets/d/1wjpo5WGLxsswjUi0MUDwKySKp3XejPfE5vdeieBFiGY/edit) is only a comparison, never target qualification.

Notation: CAN IDs hexadecimal; B0 is first byte, bit0 LSB; U(i,j)=256*B[i]+B[j], big endian. A mask test is nonzero, not equality across other bits. "Observed" means another BK, not owner car; "candidate" means uncalibrated or disputed. Treat unknown and stale as unavailable, not zero. Never transmit HS safety/status frames.

## MS-CAN 125 kbit/s (OBD pins 3/11)

| ID | DLC | Meaning / decoding | Evidence / limit |
|---|---:|---|---|
| 023 | 1 | constant 40 in C; meaning unknown | C |
| 201 | 8 | RPM U(0,1); road speed U(4,5)/100 km/h; pedal B6/2 %; B2–3 raw, torque hypothesis | M,S,T,C; A/J corroborate on HS; ignition-valid only; 15-bit masks A on HS; no MS moving calibration on target |
| 265 | 2 | B0 & 20 left, & 40 right, both 60 hazard lamp phase | C left observed, S/T right & hazard, not stalk position |
| 285 | 3 | B0 & 20 ignition ON; & 40 key/ACC candidate; 00/40/60 key modes only BL or provisional | M,T,C; verify OFF vs insertion vs ACC |
| 28F | 8 | radio/LCD flags, D4 button state; see below | M,T, owner test; release edge |
| 290 | 8 | B1–7 first seven ASCII text positions, B0 usually C0 | T, R, owner display test |
| 291 | 8 | B1–5 final five ASCII; B0 often 87, padding/query format varies | T, R |
| 295 | 7 | HVAC clutch/defrost-related frame; exact field unresolved | S lists clutch; BL lists defrost, don't merge |
| 2A0 | 4 | HVAC, temperature setpoint, AMB selector, fan/direction raw indicators | S, R; formula below; absent in C |
| 400 | 8 | trip data: current U(2,3)/10 L/100km, average U(4,5)/10, U(6,7) range km; avg speed B1 (R) vs U(0,1) (T); B0 unit flags | C,T,R,S; M overlapping fields inconsistent; FFFE invalid candidate; don't display sentinel numerically |
| 401 | 1 | DIS/LCD state or beep; Raise gate depends on status; not INFO input itself | C,T,R; BL enum not verified BK |
| 420 | 8 | coolant B0−40 °C; B2 cyclic counter, delta=(new−old)&255; B1 raw unknown | C,S,T; A corroborates coolant HS; fuel unit 0.1 vs 0.2 mL/count disputed, don't convert |
| 433 | 8 | PJB body (doors, handbrake/reverse, lighting, ambient candidate) | C,S,T,M,R; details below |
| 460 | 8 | restraint/buckle status candidate, B1 bit0 possible | S, simulator; C constant; polarity unresolved |
| 4F3 | 8 | partial VIN ASCII | C,S; don't log/show VIN unless needed |
| 4F4 | 8 | partial VIN ASCII | C,S |
| 4FA | 3 | unknown; 11 85 C8 constant in C | C |
| 501 | 3 | power/wake/key candidate | C,M; BL has more states, unverified |
| 511 | 3 | unknown, key candidate | C,M |

C contains 14 of these IDs. M/S/T add 28F,290,291,295,2A0. C is not a complete traffic census for facelift or target trim.

### 433 body state fields

- B0 high nibble doors; masks 80/40 front pair, 20/10 rear pair, 08 hatch candidate. T assigns 80 front right,40 front left,20 rear left,10 rear right; S swaps front side. J (HS) confirms 80 = driver door on his car, not target left/right. C shows door mask80 change; the other masks lack paired target observations. R's 433 path copies only high nibble to UART door status, explaining why hatch bit08 may not reach the app.
- B3 bit0 (01) handbrake, bit1 (02) reverse: T decode; R reverse candidate route; target polarity/semantics pending.
- B3 bit6 (40) high beam: M MS observation and new J HS raw 000450010004F000 -> 000450410004F000. Dipped beam and parking light not resolved; B4 wiper/light candidate only. B3 bit3 A/C candidate M.
- Ambient: stock R LCD uses C2=(((B5&3)*64)+(B6>>2)+40)&255 then display argument (2*C2−200)&255; signed raw interpretation candidate: for qualified positive range ambient C = C2−100. Actual physical calibration and negative values pending. S screenshot has alternative B7/4+4, location unclear. B2/4 guess (M) and BL B2 cabin temp are not established. Do not publish a cabin-temperature formula.
- Unknown lock, wiper, brake fluid and lighting subfields: O confirms certain states exist; S reports frame association but not reliable individual masks.

### 2A0 climate fields (stock arithmetic, not yet calibrated)

t=10*(B1>>4)+(B1&15); setpoint raw argument = FE if (B3&78)==0, otherwise (2*t + ((B2&38)!=0))&255. Candidate normal temperature t + (B2&38 ? 0.5 : 0) °C; source invalid BCD/sentinels and physical Hi/Lo profile still need qualification. AMB select B0 bit1. Fan and remaining icon bits see [R climate](RAISE_CAN_2A0_79D.md) and [HVAC indicators](../display/N12_HVAC_INDICATORS.md); don't claim all names. User car has auto climate, so 2A0 is a high-priority passive target.

### 28F LCD/INFO

T confirms 80 00 00 00 20 00 00 00 idle; fifth byte 28 SET/INFO, 30 CLOCK; 20 neutral follows. DIS-on sequence observed with A0; independent capture shows D4 bit7 also toggles with content changes, not a proven DIS-enable flag. User AVR image has separate baseline A0, INFO A8, CLOCK B0 with additional first-byte differences; this is software evidence, not a live captured stock frame. D0 mask20 lights MD IN in owner's APK test; D0 is not the INFO switch. Owner's 2000 ms UART 06 00 80 test rounded the clock: the 2007 OEM manual specifies this as long INFO/SET behavior, so the result is INFO-consistent, not a rejection of that command. Short page change remains unverified. 06 02 80 caused MD IN and is rejected. See [global LCD research](../display/MAZDA3_BK_LCD_GLOBAL_RESEARCH.md). R UART 06 control bits and CAN 401 gate still require qualification. D4 masks 08 INFO and 10 CLOCK highly supported; baseline/gating and release must be preserved. Other display annunciator details in BL sheet must not be assumed BK unless tested.

## HS-CAN 500 kbit/s (OBD pins 6/14)

A = matching AiM profile, not target-specific validation. Below cross-byte formulas infer big-endian from XML and independent M examples. For 15-bit words, mask 0x7FFF only after validity check; 0x8000 may signal invalid engine-off rather than zero. For other saturated/sentinel states preserve raw. No transmission.

| ID | Meaning / candidate formula | Source |
|---|---|---|
| 040,046 | start/key-on transient, unknown | M |
| 082 | steering parameters U(2,3)*0.1, U(4,5)*0.1 deg, U(6,7) deg/s; signedness not established | A (not in C) |
| 090 | yaw (U(0,1)&FFF)*0.1−180 deg/s; lateral (U(4,5)&FFF)*0.001−2 g; longitudinal (U(6,7)&FFF)*0.001−2 g | A, DSC equipment dependent |
| 0FD | B6−1 boost bar; B4&3F times 0.5 crank duration (unit uncertain) | A, variant-specific |
| 190 | B2 &40 brake active | M,C |
| 200 | several changing words, acceleration correlation only | M,C |
| 201 | RPM U(0,1)&7FFF; speed (U(4,5)&7FFF)/100 km/h; pedal B6*0.5%; torque word B2–3 not calibrated | A,M,J,C |
| 205 | B2&40 brake confirmed J; B2&20 kickdown A; actual torque (U(0,1)&1FFF)−512 Nm, max (U(4,5)&1FFF)−512 Nm | A,M,J,C; torque candidate |
| 20F | speed U(2,3)/100−100 km/h; brake pressure U(0,1)/100−300 bar | A,M; C differs/variant |
| 211 | B4&10 ABS fault, &20 ABS event candidate | A,C |
| 212 | warning/status flags, precise meanings not validated | M,C |
| 218 | B2−50 transmission oil temp °C | A, automatic only |
| 228 | ATX gear/selector state, M B0 P/R/N/D and upper mask gears; B1 shift flags | M,C; not applicable MTX; no target enum |
| 231 | gear B0>>4, A gear enum 0 N,1..9 gear,10 unavailable, −1 reverse conflicts unsigned nibble; ratio raw U(0,1)&FFF *10 in mV (units unclear) | A,M,C; MTX neutral/clutch exist per O but mapping unresolved |
| 240 | EPS pump status, B0 rotational correlation; unknown scaling | M comments,C |
| 250 | load B0*100/255%, timing B2/2−64°, TPS B3*100/255%, intake temp B4−40 °C | A,M |
| 2A0 | zero 4-byte frame in M HS experiment, not MS decoder | M |
| 420 | B0−40 coolant °C; B3*0.01 pressure (A XML vs DBC unit mismatch; likely bar, not confirmed); B5&10 oil pressure switch (polarity unknown) | A,C,M |
| 424 | B2*100/255% current load; B5*0.03 fuel rail pressure bar; B6*0.01 MAP pressure unit unclear in original XML vs DBC | A, variant; not in C |
| 430 | **B0*0.5% fuel level** in A; C observed 334 HS frames/16 unique, no calibrated fuel quantity; don't substitute RX8/MX5 B0/2.55 | A,C; no MS claim |
| 433 | B0&80 driver door J; B3&40 high beam J; other flags in M not verified on HS | J,C,M |
| 4B0 | FL/FR/RL/RR respective U(0,1), U(2,3), U(4,5), U(6,7), each /100−100 km/h | A,M,C; confirm wheel order before use |
| 4DA | (U(0,1)−32768)/10 degrees; J measured neutral 8000, left/right small symmetric changes | M,J; not same as 082 |
| 4EA | B0=00 off,80 on cruise in US 2008.5 Mazdaspeed3 (Madox comments); earlier M constant zero | M,C; variant candidate, distinct from 4EC |
| 4EC | B0&80 cruise on/off J; M earlier constant zero | J,M; trim dependent |
| 4F0,4F1 | configuration/identity candidates; fields unknown | M,C |
| 4F2 | odometer candidate U24(B0..2) km per simulator, M only B1–2 sure | M,[bench simulator](https://gist.github.com/mattie47/58960704168be07dce5e5a3dc76f2d3c); absent C; no target validation |
| 4F3,4F4 | VIN segments | S,C,M |

39 AiM channels include two diagnostic response signals (7E8). Do not treat them as spontaneous broadcasts. XML's multiplex selectors differ (ADV mpSBit24 mpVal14 decimal; AFR mpSBit16 mpVal52 decimal), converted DBC collapses them and uses different endian. Preserve original until ISO-TP/service interpretation verified. 10 Hz in AiM is logger sampling config, not measured CAN period.

## Additional stock Raise receive paths (not established BK network presence)

15 entries in actual V0112 and reference V0113 dispatcher; 285,2A0,400,401,433 overlap table above. Remaining: 086 steering-to-UART29; 39E fallback status; 3F3 EQ candidate; 43E alternate doors; 445 radar; 470 voice/Bluetooth keys; 482/48B settings; 79D status; 7FF no-op sentinel. See [086/39E/3F3/482](RAISE_CAN_086_39E_3F3_482.md), [43E/445](RAISE_CAN_433_43E_445.md), [470](RAISE_CAN_470_CLOCK.md), [48B](RAISE_CAN_48B_SETTINGS.md), [79D](RAISE_CAN_2A0_79D.md). 470 field (B6>>1)&3 -> 0 release,1 0x30,2 0x31,3 0x08. Not physical MODE/PREV/NEXT. No firmware modification planned here.

## Separate active diagnostic parameters (not periodic CAN IDs)

[SAE Mode 01 PID reference](https://www.totalcardiagnostics.com/support/Knowledgebase/Article/View/104/20/obd2-pids-for-programmers-technical) and [J1979 summary](https://repositorio.utfpr.edu.br/jspui/bitstream/1/16198/1/PG_COELE_2016_2_05.pdf): availability must be checked per vehicle; numerator A/B are returned PID values after headers. Standard 05 ECT=A−40; 0C RPM=(256A+B)/4 (different from 201!), 0D speed=A, 0F IAT=A−40, 10 MAF=(256A+B)/100 g/s, 11 TPS=A*100/255%, 2F fuel=A*100/255%, 42 voltage=(256A+B)/1000 V, 46 outside=A−40, 04 engine load=A*100/255%, 06/07 fuel trim=(A−128)*100/128%, 0E timing=A/2−64. Named ZJ/Z6 workshop PID data: AC_REQ, ACCS, CPP, CPP/PNP, BOO, ECT, FUELPW, FUELSYS, VPWR, RPM, VSS, MAF, TP, IAT, load, fuel trims and other signals; service does not disclose OEM numeric code for each. The [m3scan original project](https://m3scan.narod.ru/) is a further source lead for extended diagnostic PIDs, not inspected binary contents. Do not implement new diagnostics until authorized and availability is known.

## Coverage gaps

Complete target DBC not found. Need actual target passive observations with independent reference for doors/hatch, both indicators, dipped/parking light, belt, signed outdoor temperature, AC compressor/recirculation/fan/air direction, setpoint, mileage, fuel level (HS), fuel delta conversion and valid states. Cabin temperature may be a local HVAC sensor not broadcast; exact diagnostic PID unresolved. No new hardware, CAN transmission, APK or firmware changes. Keep source-specific candidates isolated. New HS 2007 evidence and AiM profile provide a real alternative to repeating the same previous sources.

Additional global sources and the critical INFO correction are in [LCD global research](../display/MAZDA3_BK_LCD_GLOBAL_RESEARCH.md). Stock adapter TX 292 is documented there separately from the 19 MS OEM/source-derived IDs, and Mazda5 38A/3BA/39F are sibling-only candidates. No runtime qualification change.
