# PJCAN capabilities and CAN signal research

Date: 2026-12-21. Target: Mazda 3 BK 2007, 1.4 ZJ-VE, manual gearbox, automatic climate, Raise RZ-MZD05 / MT8163. This is read-only research, not a firmware change. See [INFO/LCD analysis](README.md) for the separate investigation of trip-computer switching.

## Scope and evidence

- **Binary-confirmed**: public archived ESP32-C3 PJCAN 4.0.0.62 and 4.0.0.63, verified decoded image checksums; RV32+C disassembly with Capstone 5.0.3. The receive dispatcher ID set matches in both versions. Detailed addresses below refer to 4.0.0.63.
- **Client-confirmed**: archived TypeScript at [31a93c391eff5b76d2fddcb2eb0950b2f61dd64c](https://github.com/PJ82RU/pjcan-app/tree/31a93c391eff5b76d2fddcb2eb0950b2f61dd64c/src/models/pjcan), and newer [PJCAN 4.1 published JavaScript](https://github.com/PJ82RU/pjcan41-app/blob/main/docs/js/app-5c551db8.d399d527.js). Client field names, controls, protocol framing and availability flags do not prove the source or availability of a vehicle signal.
- **Vehicle-unverified**: no live trace from our BK was used in this research. No newer encrypted firmware was disassembled. No claim of identical capabilities across Mazda generations.
- Not an exhaustive reverse engineering of every ESP-IDF or application function. Includes the main application receive dispatcher, targeted signal handlers and the client models.
- Compare with [current BK CAN reference](../../docs/research/can/MAZDA3_BK_2007_CAN_REFERENCE.md). Index bytes B0..B7 and bits 0..7 from zero. Do not use any unverified mapping for transmission.

## Main receive dispatcher

Entry 0x420032a6; branches 0x420032d4..0x4200347a in 4.0.0.63. The following ten IDs are explicit dispatch cases in both archived versions, not simply constants found in the binary.

| ID | Handler (4.0.0.63) | Purpose/evidence |
| --- | --- | --- |
| 0x201 | 0x42003e40 | Engine and motion, word reads starting at B0/B1/B2, B6 direct; runtime and accumulated revolutions |
| 0x265 | 0x4200407e | Indicator state from B0 bits 5/6 |
| 0x285 | 0x420040e4 | ACC-ish state from B0 nonzero |
| 0x2A0 | 0x4200414c | Climate state, packed flags, lookup tables; shares storage with 0x3BA |
| 0x38A | 0x420043c6 | Lifecycle of a registered frame; no payload decode in this handler |
| 0x3BA | 0x420043f0 | Alternate climate parser; shared climate state, distinct bit layout |
| 0x400 | 0x420046d0 | Trip/fuel/motion calculations using overlapping word reads and scaling factors |
| 0x420 | 0x42004826 | Coolant temperature |
| 0x433 | 0x420048a4 | Two temperature channels; five door/body bits; two additional sensor bits |
| 0x460 | 0x42004b00 | Driver/passenger restraint-related bits |

0x38A and 0x3BA are newly identified relative to the target's existing reference. 0x401 is not a case in this main dispatcher (the ID occurs elsewhere); this does not prove absence from all possible RX paths. Do not infer that PJCAN necessarily needs or does not need a particular Raise gate based only on this table.

## Detailed confirmed extraction

### 0x201: engine/motion and accumulating engine counters

0x42003e86..0x42003eb4: reads a 16-bit value starting at B0 via 0x42008384, accepts a raw value no greater than 10000 and sets an active flag from the retained nonzero value. 0x42003eb4, 0x42003f9e also call the word helper at offsets 1 and 2; B6 is read at 0x42003ee6. The word helper checks offset+1 against DLC and reads adjacent bytes before passing them to a conversion helper. The byte order/scaling of each of these overlapping reads has not been fully verified here; retain independently established BK formulas where known instead of copying guessed factors.

0x42003f0c..0x42003f8c uses elapsed time and multiplies a retained engine speed value by elapsed time; adds the result to a cumulative field. 0x42003ff2..0x42004062 commits accumulated values and resets session state when engine-active state clears. This corroborates the client features for operating time and accumulated revolutions. Exact persistence frequency/units require additional trace. For Raise, counters are a promising derived feature; test timing, missing/stale frames and power-loss persistence before adoption.

### 0x265: indicators

0x420040a6..0x420040c8, 0x420040de:
```
indicator_enum = ((B0 >> 5) & 1) + 2 * ((B0 >> 6) & 1)
```
0,1,2,3 are separate observed parser states. Assign left/right only after validating orientation against target traces; both bits set gives state 3.

### 0x285: power state

0x4200410c..0x4200411c sets sensor flag bit 0 to (B0 != 0). This is an adapter heuristic, not a full decoded ignition-switch position. Keep ACC/IGN distinctions in target vehicle and handle stale frames.

### 0x2A0 and 0x3BA: alternate climate paths

Both update the same state via gp-0x6a4 in the archived binary, directly confirming their relation. The bit reader at 0x4200413c loads one byte, shifts by an explicit bit index and masks 1.

The first packed climate-state byte:
| Internal flag bit | 0x2A0 source | 0x3BA source |
| --- | --- | --- |
| 0 | B1 != 0xAA | constant 1 |
| 1 | B4 != 0 | B0 bit 0 |
| 2 | B0 bit 2 | B1 bit 6 |
| 3 | B3 bit 7 | B5 bit 2 |
| 4 | B2 bit 0 | B5 bit 3 |
| 5 | B2 bit 2 | B5 bit 5 |

Evidence: 0x42004184..0x4200422c and 0x42004428..0x420044c4. Both then select additional fields through tables and conditional decoding. This is raw internal mapping, not yet a fully named HVAC decoder. In particular the 0x2A0 handler directly reads B4, yet some BK observations report DLC 4. Do not access B4 in a new implementation without checking length; do not assume all supported car models have the same frame shape. 0x3BA availability on our BK has not been established, and no new HVAC transmit command is proposed.

### 0x38A: registered transaction/lifecycle

Adjacent routine 0x4200437a..0x420043b8 initializes ID 0x38A, DLC 8, B0=0x40 and the remainder zero, then calls registration with a frame object and stores a flag. Receive case 0x42003404..0x42003420 calls 0x420043c6: if the object flag is set, calls removal/cleanup with the frame object and clears the flag. It does not read received frame data. Exact subsystem/trigger not yet proven; classification as a request/acknowledgement lifecycle is consistent with the code but not a vehicle-proven command. Do not inject this packet just to test it.

### 0x400: trip/fuel

0x420046d0..0x42004810 reads four words via helper 0x42008384 with starts 0,3,1,2 and updates two related state structures. Several values have configured scaling and ratio calculations. Client exposes current/average fuel display and calibration ratio; do not infer instantaneous litres/100 km or pulses directly from an unnamed word. Compare known BK reference and actual speed/consumption logs first.

### 0x420: coolant

0x4200485c..0x4200487a:
```
if B0 == 0xFF: internal_value = 0
else: internal_value = signed_int8(B0 - 40)
```
The non-sentinel normal-range interpretation is degrees Celsius, e.g. raw 130 -> 90 C. Display 0xFF as unavailable in our app rather than misleading 0 C. Preserve freshness checks. This is corroborated by previous target research; not a new hardware test.

### 0x433: body/temperature

Temperature extraction at 0x420048d8..0x420049aa, sign/control alternatives at 0x42004a98..0x42004ae6:
- first raw magnitude B2, control bit B1 bit 0;
- second raw magnitude B6, control bit B5 bit 0;
- each zero magnitude has its own zero path; nonzero paths use float operations and shared constant addresses 0x3c0d058c, 0x3c0d0590, 0x3c0d0550.
- Both outputs form an 8-byte state (two word values, gp-0x654). The client exposes inside/outside values, but exact channel identity, sign convention and scaling are not asserted. The targeted run's initialized-data output did not recover the referenced constant values. Need data mapping/real logs before claiming exact temperatures.

0x420049ae..0x42004a3c: body status flags are updated in storage gp-0x694:
| Body state bit | Frame bit |
| --- | --- |
| 0 | B0 bit 7 |
| 1 | B0 bit 6 |
| 2 | B0 bit 5 |
| 3 | B0 bit 4 |
| 4 | B0 bit 3 |

This matches five raw fields (four doors and trunk in historical client schema); exact side ordering / open polarity for our BK is a live-capture task; current known front-left behavior in Raise is not overwritten. New client supports front/rear side swaps. Do not assign hood to an arbitrary one of these bits.

0x42004a40..0x42004a84 additionally maps B3 bit 0 and B3 bit 1 to sensor state bits 1 and 2. Labels/polarity for this pair need schema and vehicle cross-check. Not asserted as headlights or handbrake.

### 0x460: restraint-related flags

0x42004b28..0x42004b4a:
- B1 bit 5 -> internal sensor bit 3;
- B1 bit 6 -> internal sensor bit 4.
The archived client schema labels those internal bits driver and passenger belts. Raw bit polarity (buckled vs warning/occupied state) and applicability to our trim need passive confirmation. No assumption of passenger occupancy or SRS command capability.

## Additional client capabilities

The client API is separate from vehicle CAN; API operation IDs below are NOT arbitration IDs. Historical and current schemas differ; do not mix byte layouts between releases.

| Capability | Evidence in published clients | Applicability to Raise / MT8163 |
| --- | --- | --- |
| Live engine data | EngineValue exposes run time, accumulated revolutions, load, throttle, coolant | reuse verified 0x201/0x420 decoding |
| Lifetime counters | EngineConfig carries lifetime seconds/revolutions; historical schema two uint32 counters; current schema totals combined 64-bit storage | derive locally and persist infrequently; exact wire compatibility not needed |
| Fuel | FuelConfig adjustable ratio; current/average values and unit selection | calibrate only after verifying 0x400 and 0x201 |
| Board voltage | DeviceValue voltage, UI indicates averaged measurement (10 s) | source may be local ADC rather than CAN; use only if hardware supports accurate calibrated measurement |
| Temperatures | TemperatureValue inside/outside; new client 3 bytes (availability flags + two signed values); historical schema uses wider values, including external /10 conversion | test both 0x433 channels, retain unavailable state |
| Body | four doors, trunk, newer bonnet field; DoorsConfig frontReverse/backReverse/frontBackReverse | useful configurable door mapping; bonnet not yet traced |
| Turn/ACC/belts | sensor model fields and receive handlers above | useful status; raw polarity and freshness checks |
| Steering buttons | SWValue reports resistance, button ID, press type and action; historical six buttons x five action types; single/double/triple/long variants | existing Raise MODE/Prev/Next logic, not evidence our ADC wiring permits all actions |
| LCD | static/blinking/moving text, logo length 12, greeting 32, layout timing/delay, date/time/weekday and 12/24h clock | independent text/display work; preserve unrelated live LCD state |
| Trip computer | client button actions + archived INFO setter | confirmed press/release mapper, see separate README |
| Bose | audioPLT/FM/mute/volume/start volume/balance/fade/bass/treble/CenterPoint fields | only promising for actual compatible Bose equipment; do not send unknown commands |
| Head unit protocol | HeadUnitConfig has separate button/climate/doors/onboard enables, UART reversal, holdToFlip; client enum includes Raise HM_ND00/01/03, SimpleSoft RP5-MZ-002, PJCAN | useful to compare protocol abstractions; not proof of wire compatibility with our RZ-MZD05 |
| Car presets | current app lists BK, BL, GG, GH, CX-7, CX-9, Mazda5 | avoid assuming one parser or feature applies to all |
| Raw CAN scanner | version 4.1 scanner API with batched ID / bytes / DLC / timestamp | strong model for our diagnostic app |

### PJCAN 4.1 scanner wire framing

Published current JS parses API 0x06 response as 337-byte payload: one count byte plus space for sixteen 21-byte records. Each record holds u32 CAN ID, eight data bytes, u8 DLC and u64 timestamp. API 0x07 controls a scanner enable/disable operation with a two-byte payload. Timestamp unit and bus timestamp origin not established. For our own implementation, keep capture mode passive by default, display per-ID rate, last seen, DLC, changed bytes, raw and known decoded values, and export with timestamps. Reject malformed lengths. Avoid unnecessary UART load by buffering and limiting update rate. This is an interoperability/design reference, not a requirement to copy BLE or UI.

## Prioritized backlog (not implemented)

1. **High confidence:** add 0x420 coolant, 0x265 indicators, candidate 0x460 restraint fields, ACC status and known 0x433 body signals to the receive-only decoded monitor. Retain raw values and explicit unavailable state.
2. **High value:** passive 0x433 two-channel temperature, precise bit polarity and mappings on BK; capture climate preset changes and check actual 0x2A0 DLC; observe availability of 0x3BA without injecting traffic.
3. **Derived local data:** engine run time and cumulative revolutions (using verified RPM, monotonic clock, bounded time intervals); persistence with low write rate.
4. **Diagnosis:** canonical ID table, lengths/frequency/last seen/changed bytes, timestamped export. Add doors mapping settings only after confirming physical mapping.
5. **Separate issue:** follow [INFO findings](README.md); isolate the D4 state-change toggle rather than alter multiple variables at once. No firmware build in this phase.
6. **Lower priority:** fuel calibration, voltage source, optional welcome/LCD display settings, Bose and additional button gestures only after validating relevant hardware and available signals. No claim that all of these exist on the user's car.

## Reproduction and documentation

- [PJCAN archived firmware release source](https://github.com/PJ82RU/pjcan-app/tree/31a93c391eff5b76d2fddcb2eb0950b2f61dd64c/docs/firmware)
- [PJCAN current distribution/app](https://github.com/PJ82RU/pjcan41-app)
- [Archived CAN frame struct](https://github.com/PJ82RU/esp32-c3-canbus/blob/b34eb307772df8f5abeb62b3789aebb5d4be1c6a/src/can_frame.h)
- [Reference: an independent 2006 Mazda 3 MS-CAN observation](https://support.starline.ru/communities/10/topics/127122-mazda-3-2006), useful cross-check of 0x201, 0x265, 0x285, 0x2A0, 0x420 and other IDs; user report, not manufacturer definition.
- [Capability workflow](../../.github/workflows/pjcan-capabilities.yml), [completed run 50871743310](https://github.com/14vvp93/mt8163_canbus/actions/runs/50871743310).
- [Targeted signal workflow](../../.github/workflows/pjcan-signals.yml), [completed run 50871963720](https://github.com/14vvp93/mt8163_canbus/actions/runs/50871963720), [derived disassembly artifact](https://github.com/14vvp93/mt8163_canbus/actions/runs/50871963720/artifacts/17468816121) (14-day retention; repeat workflow for a fresh report).

All binary computation ran on GitHub Actions; no upstream firmware copied into the repository. No flash, no new UPG, no change to production Raise source.

### Engine load field follow-up (2026-12-22)

Historical StructEngineValue defines load at packed offset 20 and throttle at 24. Handler 0x42003eb4 reads word at byte offset 1 (B1/B2), scales it and stores at sp+0x34 (state base sp+0x20); 0x42003ee6 reads B6 and stores scaled result at sp+0x38. Both are zeroed when engine inactive. This establishes the firmware field mapping, not the physical meaning of the overlapping word on BK. Exact scaling and byte order remain pending; targeted workflow now prints literal addresses and word conversion helper. No production firmware changes.

### Engine scaling follow-up

Run [50930490903](https://github.com/14vvp93/mt8163_canbus/actions/runs/50930490903) succeeded. Word conversion 0x4200de8a shifts first byte left eight and ORs second byte (big endian). Literal values at 0x3c0d0548/54c/550/554 are respectively 1000.0, 0.5, 60.0, 100.0. Load and speed candidate use the same ROM float helper 0x400007bc as accumulated revolutions scaling by 60; interpreted as division. Throttle uses distinct helper 0x40000854, interpreted as multiplication. Thus candidate load = BE16(B1,B2)/1000, throttle = B6*0.5, speed candidate = BE16(B2,B3)/100. RPM is BE16(B0,B1), rejected above 10000. ROM operation identities inferred from arithmetic context, not independently symbol-verified. Overlapping load word is suspicious; validate against actual BK frames and reference OBD load before exposing as percent. No production change.
