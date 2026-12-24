# Mazda 3 BK — CAN Bus & Trip Computer

## Latest field baseline and experiment
0.1.3 confirmed working by owner; both CI workflows passed. Stock climate display works without CAN adapter. 0.1.4 removes only experimental DIS startup pair; normal 28F/290/291/292 and 50C traffic retained. Owner vehicle test: BC switching fails without DIS startup. 0.1.5 restores the 0.1.3 startup and omits only 0x292; field validation pending.


**Engineering reference | 22 December 2026 | Consolidated research edition**

Target: Mazda 3 BK 2007, ZJ-VE 1.4 MTX, automatic climate control, MT8163 Android 9, Raise RZ-MZD05.

## Validated field baseline — 0.1.1 (24 December 2026)

Target: Mazda 3 BK 2007, Raise RZ-MZD05, SIMPLESOFT profile. Owner accepted 0.1.1 after vehicle testing; retain this baseline. Firmware commit `9d152b06f5fad53af3accaa6dce36a7e5172c5f9`. CI: [Minimal Trip #98](https://github.com/14vvp93/mt8163_canbus/actions/runs/51581941842), [Offline regression #510](https://github.com/14vvp93/mt8163_canbus/actions/runs/51581941851), both successful. [UPG artifact](https://github.com/14vvp93/mt8163_canbus/actions/runs/51581941842#artifacts).

| Version | Result |
|---|---|
| 0.0.8 | INFO page change and reset work; long actions delayed until release. |
| 0.0.9 | Long NEXT/PREV trigger during hold; owner reports excessive response time. |
| 0.1.0 | 1000 ms CAN pulse fails: NEXT changes page instead of reset; CLOCK entry fails. |
| 0.1.1 | Restored 2000 ms CAN pulse, 700 ms physical hold threshold and immediate scheduling; owner accepted. |

MODE long enters, MODE short exits; NEXT short advances, NEXT long resets; PREV long enters CLOCK, PREV short steps. Long actions fire once during hold; release does not repeat. MUTE retains 2000 ms profile selection threshold. SIMPLESOFT nominal group period 212 ms; long pulse uses ten successful groups then release. Short INFO uses two active groups with 70 ms repeat and 30 ms release scheduling after group completion. Active INFO payload 8000000028000010; neutral active-menu payload 8000000020000000; CLOCK active payload 8000000030000008. Group order 28F/290/291/292; 292 payload 0000000020000000; radio 50C 110200 nominal 620 ms. These are implementation settings, not a newly measured 0.1.1 wire trace. Do not shorten long CAN pulses without new evidence. Preserve the working protocol and stock IAP path. Eight profiles remain; only SIMPLESOFT is the accepted baseline.

Evidence boundary: owner acceptance is not a separately logged test of every clock subfunction or repeat flashing. No new physical capture or APK update in this checkpoint. Artifact manifest remains test-channel metadata. Historical failures below are retained as research history, not current status.

## Executive summary (historical, superseded by field baseline above)

SimpleSoft switches the OEM trip computer on the target vehicle. Raise does not yet reproduce that behavior, despite matching four observed 0x28F payloads. CLOCK works. Grouping 0x292 and adding periodic 0x50C did not resolve the tested failure. No independent DIS ON command has been established. Preserve the V0113 baseline and separate OEM display control from passive Android telemetry.

## Quick reference

| CAN ID | Function | Evidence boundary |
|---|---|---|
| 0x201 | RPM, speed, pedal candidates | Scale requires target calibration |
| 0x265 | Turn indicators | D0 masks 0x20/0x40 |
| 0x285 | Ignition/key state | 00/40/60 observed |
| 0x28F | LCD flags, INFO, CLOCK | D4 bits 3/4; bit 7 not proven DIS enable |
| 0x290–292 | LCD text and auxiliary record | 292 semantics unresolved |
| 0x2A0 | HVAC | BCD setpoint; validate flags |
| 0x400 | Trip computer values | FFFE unavailable; scales require calibration |
| 0x401 | Display state feedback | Not an INFO command |
| 0x420 | Coolant, fuel/distance candidates | D0−40; other scales unresolved |
| 0x433 | Body, doors, temperature | Cabin and ambient formulas unverified |
| 0x460 | Belt/system candidates | Polarity unresolved |
| 0x501/511 | Wake/power traffic | Sender not established |
| 0x50C | Radio presence candidate | SimpleSoft 110200, about 620 ms |

MS-CAN: 125 kbit/s, OBD pins 3/11. HS-CAN: 500 kbit/s, pins 6/14. Do not transfer mappings across buses or vehicle generations without validation. D0 denotes the first payload byte.

## Evidence and scope

Physical observations, capture evidence, static analysis and hypotheses are distinct. Historical CI passes do not establish current deployment or hardware correctness. All 33 review reports are included below, with original source links and blob identifiers. Historical repetitions are retained to preserve evidence; this is not a claim that every underlying repository file was fully read. The 12 remaining large public_worker files were deferred by agreement. Tools and launcher repositories are excluded. The Ukrainian master remains unchanged.

## Comparative display protocol

| Implementation | D4 idle / INFO / CLOCK | Nominal interval |
|---|---|---|
| Nano 2018 | A0 / A8 / B0 | 250 ms |
| FREE | A0 / A8 / B0 | 250 ms |
| STM32 2019–2024 | A0 / A8 / B0 | 250 ms |
| MANYA | 20 normal; A8/A0 pulse | 250 ms |
| chencaidy STM32 | 20 / 28 | ~102 ms |
| NRoach/subnebula | 20 / 28 / 30 | 100 ms |
| SimpleSoft | A0 outside, 20 menu, 28/30 | ~212–215 ms |
| Raise | Trial-dependent | ~108–200 ms |

The three long SimpleSoft captures contain 134, 71 and 51 frames of 0x50C, all payload 110200. Median intervals are 619.68, 619.45 and 618.39 ms. Neither 0C0100 nor 010200 occurs in those captures; 0x58C is absent from all eight audited captures. This does not rule out electrical startup traffic outside recording windows. See [capture audit](https://github.com/14vvp93/mt8163_canbus/actions/runs/51123191053).

## Implementation priorities

1. Preserve the stock bootloader and V0113 functionality; retain the V0112 backup.
2. Compare wake-to-first-successful-INFO state, including 0x401/400 feedback and sender attribution.
3. Verify the exact deployed commit and current CI before testing one new factor.
4. Develop passive Android telemetry independently, with raw values, freshness and explicit unavailable states.
5. Do not repeat isolated 0x50C, 0x292 grouping or matching 0x28F as new hypotheses.

## Audit accounting

| Source | Inventory | Limitation |
|---|---:|---|
| mt8163_canbus | 331 Markdown paths | 304 name matches, not full-read proof; 27 classified separately |
| public_worker | 83 text files | 12 full, 5 partial, 11 duplicates, 43 excluded, 12 deferred |
| mt8163_esp32 | 3 relevant documents | 5 excluded |

[Ukrainian master and original executive synthesis](CANBUS_MASTER_REPORT_UK.md) · [Main audit ledger](research/AUDIT_LEDGER_RECONCILIATION.md) · [Archive ledger](research/AUDIT_LEDGER_PUBLIC_WORKER.md)

## Navigation

- [1. Architecture and project rules](#1-architecture-and-project-rules)
- [2. Archived CAN, EATC and PJCAN](#2-archived-can-eatc-and-pjcan)
- [3. Audit scope and ESP32](#3-audit-scope-and-esp32)
- [4. Migration manifest audit](#4-migration-manifest-audit)
- [5. Public worker archive](#5-public-worker-archive)
- [6. Project status history](#6-project-status-history)
- [7. Android CAN bridge, LCD and climate](#7-android-can-bridge-lcd-and-climate)
- [8. Android field tests and AutoCAN replacement](#8-android-field-tests-and-autocan-replacement)
- [9. Mazda BK CAN reference](#9-mazda-bk-can-reference)
- [10. Stock Raise CAN handlers](#10-stock-raise-can-handlers)
- [11. CAN transport and public captures](#11-can-transport-and-public-captures)
- [12. Telemetry and CAN models](#12-telemetry-and-can-models)
- [13. SimpleSoft, climate and SPI](#13-simplesoft-climate-and-spi)
- [14. HVAC and LCD composition](#14-hvac-and-lcd-composition)
- [15. LCD and INFO addendum](#15-lcd-and-info-addendum)
- [16. LCD source review](#16-lcd-source-review)
- [17. Native trip computer and field captures](#17-native-trip-computer-and-field-captures)
- [18. PJCAN, INFO and stock buttons](#18-pjcan-info-and-stock-buttons)
- [19. LCD startup and radio presence](#19-lcd-startup-and-radio-presence)
- [20. Stock INFO, digits and SPI](#20-stock-info-digits-and-spi)
- [21. CAN clocks and interrupts](#21-can-clocks-and-interrupts)
- [22. UART service and AVR](#22-uart-service-and-avr)
- [23. CAN–UART telemetry](#23-canuart-telemetry)
- [24. IAP and UPG](#24-iap-and-upg)
- [25. Buttons, transport and recovery](#25-buttons-transport-and-recovery)
- [26. CAN runtime reliability](#26-can-runtime-reliability)
- [27. Residual audit and Mazda6](#27-residual-audit-and-mazda6)
- [28. CAN, ADC and UART runtime](#28-can-adc-and-uart-runtime)
- [29. Static analysis](#29-static-analysis)
- [30. Updater and stock image boundaries](#30-updater-and-stock-image-boundaries)
- [31. V0113 foundations](#31-v0113-foundations)
- [32. V0113 integration](#32-v0113-integration)
- [33. PJCAN reference](#33-pjcan-reference)


---

## 1. Architecture and project rules

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/MASTER_REVIEW_ARCHITECTURE_UK.md)
Source blob: `df85decd6457a774c698b84890bd3a3500d3c31c`


- [AGENTS](https://github.com/14vvp93/mt8163_canbus/blob/main/AGENTS.md): current stock-preserving V0113, V0112 recovery, main only, GitHub Actions, preserve qualified functionality, isolate diagnostics, Java17 API28, no unapproved physical operations.
- [README](https://github.com/14vvp93/mt8163_canbus/blob/main/README.md): standalone Raise research, firmware/arm_probe, android/core, host, uart, tools/reverse; pinned public_worker8794b5e evidence. Historical no APK statement superseded by test APK.
- [Android README](https://github.com/14vvp93/mt8163_canbus/blob/main/android/README.md): nine raw groups201/420/265/433/285/400/460/2A0/295; 3s host timeout plus firmware freshness; no competing ttyS2 reader. Historical offline-only transport superseded by bridge field tests.
- [Architecture](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/ARCHITECTURE.md): current V0113 stock preserving, native COBS CRC16 19200 8N1 future only; canonical n12_app/core/runtime/telemetry/protocol, native_session.mjs, n12_lcd.h. Core-only profile excludes exploratory gesture/local numeric routes, retains freshness and transport. No offline qualification implies physical delivery.
- [Roadmap](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/ROADMAP.md): staged recovery, passive telemetry, foreground owner, TX queue, placement, functional integration. Actual V0112 backup obtained; physical restore not verified in this document. INFO short ON, preserve MODE and 10s timeout, NEXT advance PREV-long reset, no guessed DIS enable; PJCAN/292/startup trials listed, later field evidence supersedes proposals. Historical Android deferral not current prohibition on existing test APK. 116KiB numerical loader limit not permission. 
- [Reverse tools](https://github.com/14vvp93/mt8163_canbus/blob/main/tools/reverse/README.md): read-only UPG codec, sparse disassembly, SHA-pinned inventory and two 128KiB backup comparison. Codec roundtrip not flashability. No new computation or firmware changes.
Six documents reviewed, remaining STATUS/MIGRATION large documents require separate passes. Cross-repository review incomplete.

---

---

## 2. Archived CAN, EATC and PJCAN

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/MASTER_REVIEW_ARCHIVED_CAN_UK.md)
Source blob: `bc43fe454d1a78921ba0a93d04887e897333085c`


Source pinned public_worker 8794b5ec1453aa452e69715e7d7fa41903d7782c, artifacts/AutoCan/research. All ten fetched fully.
- MAZDA_PROTOCOL_COMPARISON: AutoCAN41.0.1.20260427 Mazda14 IDs37,12326–12329,14011–14012; Raise mixed1870/1871/1873/1874/1891/1921/1979/1980/6481/6482/6756; old1876/1877. UART16 LE speed/100 and RPM inferred, signed aget-byte DEX confirmed multiply256 not unsigned. UART24 D0 bit0 gate, bits2..7 hood/trunk/RL/RR/FL/FR. MODE key11->285->314 not INFO. SimpleSoft default2E/38400 not measured. FD40 doors distinct FC40 trip.
- RAISE_BK_CABIN_SENSOR_DIAGNOSTIC_EVIDENCE: B1251 open/B1253 short, U0140/U0155/U0184/U0516. No numeric BK DID.
- RAISE_BK_EATC_DIAGNOSTIC_COVERAGE: Autel2.22 p27 EATC live data EU/general ZJ2003–06 and Z6/LF2007 other market; CanDo11.30 p124 2006 LF no live data. FORScan discovery not sensor support. No exact target request.
- RAISE_PJCAN_ALTERNATIVE_CABIN_SOURCE: BL433 D2/D6 raw/4+3.5 tentative; BK D2=08 constant gives5.5 without reference; Raise ignores D2. Later decoded archive supersedes early no plaintext statement.
- RAISE_PJCAN_BK_TEMPERATURE_GATING: BK/BL/CX7_REST UI, independent isIn/isOut, bitset order not independently validated.
- RAISE_PJCAN_BINARY_AUDIT: 4.1.7.243 1187840B SHA c1746c63f749211308bd57d024724b187781ebfe9885c34294567584101446e6 entropy7.999833, not cipher identification.
- RAISE_PJCAN_COMPARISON: API91 engine25B, B1 movement9B, C1 sensors1B, D1 temperature; these not CAN. Manuals unavailable in historical review. Later old gzip firmware decoded separately.
- RAISE_PJCAN_CORPUS_AUDIT: five protected-looking images1134592–1187840B entropy7.999826–7.999865 no repeated aligned16B blocks. Not proof of cipher.
- RAISE_PJCAN_SCANNER_AND_BK_DIAGNOSTIC_MAP: API06 count+16*21=337B, API07 enabled/shutdown default5 unknown unit. Poll500ms nominal32 records/s not lossless. UI treats timestamp ms but actual device units unknown, export omits DLC/direction, cloud batches30. IC DataLogger ODO COUNT/TACH/SPEEDOMETER/ECT_GAUGE/CCNT_HE/NUMKEYS not passive IDs. Generic EATC733 configuration candidate not verified request address. No guessed requests.
- RAISE_PJCAN_TEMPERATURE_PROTOCOL: API D1 new3B flags+signed int8 in/out for major>=4 AND minor>=1 AND build>=2; old4B signed int16, outside/10 valid, inside not marked valid. D3 view. IV and encrypted chunks<=496, device decrypt suggested not proven cipher.
Conclusion: archive adds UART profile distinctions, door gate and diagnostic coverage; no new verified native BC switching or cabin PID. No new firmware/APK changes or live tests. Global audit count remains provisional.

---

---

## 3. Audit scope and ESP32

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/MASTER_REVIEW_ESP32_SCOPE_UK.md)
Source blob: `6016434eeb310a981fe59c3c50d22fe6b1208e88`


Owner-approved scope: mt8163_canbus, public_worker (CAN-related only), mt8163_esp32. Exclude mt8163_launcher, mt8163_tools and their mirrored documentation. External Mazda CAN sources retained.
ESP32 tree has eight text paths. Three CAN documents fully read:
- [README](https://github.com/14vvp93/mt8163_esp32/blob/main/README.md): current USB-only, queue4096, RX/USB separate cores; GPIO4 disconnected CTX pulled high, GPIO6 unwired. Historical WiFi/1024 USB queue text superseded. Device receive timestamps microseconds since boot, host receipt not wire time; sequence and loss counters, marker ACK processing time. Stable-bit wizard 17 two-second windows, five reverse cycles, two negative controls, >=3 samples per state; numeric three training points + holdout, 8/16-bit signed/unsigned endian affine candidates. No automatic physical validation.
- [FLASH](https://github.com/14vvp93/mt8163_esp32/blob/main/docs/FLASH.md): provisional ESP32-S3 4MiB profile, historical WiFi instructions superseded, no new flash.
- [Strategy](https://github.com/14vvp93/mt8163_esp32/blob/main/docs/RESEARCH_STRATEGY.md): MS125/HS500 distinct; 201 RPM BE0..1 speed BE4..5 /100 candidate; 420 D0-40 and D2 counter uncalibrated; 433 D0 bit7 door and D3 bit6 high beam candidates;265 D0 bit5 left indicator candidate. Historical confidence superseded by later target captures where available. Separate passive CAN, diagnostic PID and UART. Evidence status unknown/candidate/observed/verified_on_target/rejected. Five reverse cycles across two clean sessions, three numeric training points plus independent holdout. No cross-bus latency inference from sequential captures. Retain original CSV, hashes, boot boundaries and loss counters. TWAI listen-only erratum requires hardware isolation. CI50306874920 historical software pass.
Remaining five ESP32 text paths are two CMakeLists, requirements and two SWD readmes; excluded from CAN signal/BC semantic scope, not marked read. No new hardware tests. Prior 417 denominator obsolete after scope change; exact global audit ledger reconciliation pending. No firmware modifications.

---

---

## 4. Migration manifest audit

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/MASTER_REVIEW_MIGRATION_UK.md)
Source blob: `57afcca38b7b3cd9390966568d9716707d80ec4f`


[Manifest](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/MIGRATION.md): 65500 characters, 178 mapping rows, 20 excluded entries. Import #1 publication failed due workflow permission; #2 succeeded. Pinned archive 8794b5ec1453aa452e69715e7d7fa41903d7782c. Manifest declares byte-identical imports at migration time; current HEAD equality not independently rehashed. Avoid rereading same pinned source where destination already reviewed. 178 includes code and JSON, not 178 documentation files.
Important excluded source documents still require scope review: MAZDA_PROTOCOL_COMPARISON, RAISE_BK_CABIN_SENSOR_DIAGNOSTIC_EVIDENCE, RAISE_BK_EATC_DIAGNOSTIC_COVERAGE, RAISE_PJCAN_ALTERNATIVE_CABIN_SOURCE, RAISE_PJCAN_BINARY_AUDIT, RAISE_PJCAN_BK_TEMPERATURE_GATING, RAISE_PJCAN_COMPARISON, RAISE_PJCAN_CORPUS_AUDIT, RAISE_PJCAN_SCANNER_AND_BK_DIAGNOSTIC_MAP, RAISE_PJCAN_TEMPERATURE_PROTOCOL. Source archive links in manifest. NEXT_CHAT_HANDOFF and RESEARCH_STATUS/INDEX historical; external bootloader/Toyota/VW only relevant if CAN-specific. Four excluded code/JSON files not documentation.
Manifest inspected structurally, mapping names and exclusions; no claim of independent hash validation or complete semantic review of mapped files. No firmware changes. Prior global count not reconciled.

---

---

## 5. Public worker archive

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/MASTER_REVIEW_PUBLIC_WORKER_UK.md)
Source blob: `f5de15c134241f167c696386b8c53e2ebcd37954`


Inventory: 79 md/txt/rst paths. Six files read completely, eleven exact SHA duplicates identified (temp/mt8163_tools-development/docs/ mirrors docs/): ARCHITECTURE, BLUETOOTH_BINDER_CONTRACTS, PROJECT_COMPREHENSIVE_SUMMARY, SOURCE_INFO_FIRMWARE_ANALYSIS, hooks/LSPOSED, modules/accessory/ANALYSIS and BLUETOOTH_SERVICE, modules/events/ANALYSIS, modules/voltage/ANALYSIS, LSPOSED and SYSTEM_SERVER. Duplicate content still requires canonical review where relevant.
### Read
- artifacts/AutoCanUpgrade/README.md: static JADX/APKtool, smali authoritative.
- artifacts/AutoCanUpgrade/reports/ANALYSIS_UK.md: MT8163 ttyS2, fallback38400 not runtime19200, RX512/ring1024; Raise folder raise (not rise), SimpleSoft simpplesoft .UPDE. Startup deletes /mnt/sdcard/raise before scan; first matching filename substring, no model validation. Handler4 idle1000ms not error. D9/69 complement checksum, report selector02 conflicts with earlier archived DEX08, retain version distinction; block BE24, no Android signature validation. Later loader audit resolves additive integrity. No new live update.
- artifacts/AutoCanUpgrade/reports/APK_CONTENTS.txt: 20 archive entries, classes.dex633216 bytes.
- artifacts/AutoCanUpgrade/reports/HANDLER_INDEX.txt: generated index of queue idle/send paths, not independent evidence.
- docs/hooks/LSPOSED.md: system_server McuService.onBattery subCmd3 unsigned param0/10; after-hook preserves stock low voltage logic, offset applied to field. MCU packet not proven CAN voltage.
- artifacts/framework/README.md: generated report run44771655098, no semantic findings.
### Remaining
Large framework MCU report (5.45MB), raw strings (20.14MB), VDEX dependencies (4.40MB), logcats and generated indexes require targeted CAN extraction; not marked read. Bluetooth/media/audio excluded from report scope, but mixed documents need relevant-section review. No firmware changes. Six read + eleven duplicate paths identified, not seventeen new unique reads. Full audit incomplete.

---

---

## 6. Project status history

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/MASTER_REVIEW_STATUS_UK.md)
Source blob: `9fdadced448b624be3cefd56b89d8e75aa4bc07e`


Source [STATUS](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/STATUS.md), read in three contiguous character ranges 0–18000,18000–36000,36000–end.
- Historical migration 8794b5e / import48806013077. Correct 28F source bit5->D4.4/D7.2, bit6->D4.3/D7.4. ADC selectors4/10, 39 callbacks not43. Candidate byte coverage93.01%, not semantic closure.
- Offline #40–47 stock UART/CAN/state/service/ADC models; #62–109 source arbitration, bounded transport, lifecycle, loss, freshness and stack optimization. BSS1232 historical, UART batch frame144->56, scheduler step256->176 then104. No measured hardware throughput.
- #110–120 passive motion, body arbitration, ambient, typed snapshots and public replay14292 MS frames,7 sessions,29088 identical UART bytes. Short401 DLC1..8 zero fill, presence distinct from D3 flag.
- #120 onward INFO pulse/gesture/local LCD experiments isolated; no native reset qualification. Core profile CI49780737700/49780737665 identical synthetic/public traces267033/338670 bytes; full/core BSS1408/1344, text12242/10782. Later stock-preserving V0113 selected.
- Actual owner V0112 two131072-byte reads,256 CRC blocks, loader identical reference, 15 dispatch IDs and08002D26 observer confirmed. Restore not demonstrated. Historical loader absent statements superseded.
- V0113 package4 dry-run3320 flash/142 RAM, package9 active5612/232; later optimization documented separately. No blanket flash approval from CI.
- INFO long press clock rounding is OEM-consistent; short page switching failed. Persistent UART06 LEN04 missing P1 reads stale20000D0C confirmed static, causality unproven. Center label independent of left trip values; short MODE exits,10s idle timeout.
- PJCAN trial #121 failed native switching despite accepted queue. Independent sender, A0/20 release variants, grouped100-tick scheduling explored. Owner ON capture matches four SS28F payloads, 400 unchanged. SS extra50C and different501/511/401,292 cadence mismatch; 295 matches. Group and startup trials documented separately; later physical failure supersedes pending notes.
- STATUS ends at integration #141 active link236B over6144; offline368/public98 passed. GC change proposed, not current HEAD status. Do not treat historical CI pending as present failure.
No firmware changes. One complete document added to review count; global ledger reconciliation pending.

---

---

## 7. Android CAN bridge, LCD and climate

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/MASTER_REVIEW_ANDROID_BRIDGE_UK.md)
Source blob: `839af9fa6da3b764c8f7200f3ccb68069430a37c`


20 documents fully read as part of the wider review.
- [Binder contract](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/AUTOCAN_CUSTOM_BINDER_CONTRACT.md): pinned public_worker 8794b5e, CanService DATA_CTRL_SERVICE, ICustomDataServices transactions1 String,2 byte[],3 register,4 unregister; callbacks1/2. Stock TX logging only. LSPosed bridge required, single UART owner.
- [Cabin temperature](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/BK_CABIN_TEMPERATURE.md): OEM actual cabin sensor distinct from setpoint; DTC B1251/B1253, ignition fault substitutes25C, running fault holds last. OEM MS chart lists ambient and AC but not cabin. 295/2A0 no verified actual cabin mapping. FORScan Lite EATC PID selection unavailable per owner; Autel coverage claims vs XTOOL absent live data, no validated diagnostic address/PID. Read-only validation needed.
- [Data render fix](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/BK_DATA_RENDER_FIX.md): overescaped regex and literal newline caused blank DATA candidate; fix delimiter, physical pending.
- [Stable dashboard](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/BK_STABLE_DASHBOARD.md): fixed26dp rows, two columns, unavailable dash, no new decoding.
- [Basic tester](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_ANDROID_BASIC_TESTER.md): standalone APK, LSPosed com.hcn.autocan, bench firmware required for BK reports; raw groups, candidate door mask, engine/coolant/fuel, LCD and export.
- [Binder client](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_ANDROID_BINDER_CLIENT.md): explicit binding, transactions2/3/4, generation guard, unregister/unbind, synchronous latency concern.
- [Bridge boundary](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_ANDROID_BRIDGE_BOUNDARY.md): validate exact BK control, strip FD/checksum for stock packer, validate complete FC report; no arbitrary UART.
- [Bridge RX](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_ANDROID_BRIDGE_RX.md): authorized callback separate from stock map, profile/update guard, one pending delivery, one-way transaction2, drops on backpressure.
- [Bridge TX](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_ANDROID_BRIDGE_TX.md): exclusive UID/package, mixed packet type3, exact Mazda decoder, update guard, synchronized stock sendData; historical package-only authorization superseded.
- [LCD body](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_ANDROID_LCD_BODY.md): LEN15 CMD07 12 printable ASCII padded spaces, stock packer adds FD/checksum.
- [LCD live](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_ANDROID_LCD_LIVE.md): valid BK session and captured successful stock source required, one write, 5s restore attempt, next stock write wins; manual restore/STOP/unregister attempt restoration. Binder string1 BK_LCD_SET:/BK_LCD_RESTORE only, signed client. Host write not LCD ACK; link loss may prevent restoration.
- [LCD overlay](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_ANDROID_LCD_OVERLAY.md): pure Java state, latest original, commit only successful writes; historical model not live hook.
- [Live UI](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_ANDROID_LIVE_UI.md): explicit foreground session, connect/RX timeout3s, keepalive1s, manual HEX disabled.
- [Reconnect](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_ANDROID_RECONNECT.md): distinct ServiceConnection/callback generation, reject late events, no auto restart.
- [Signature](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_ANDROID_SIGNATURE.md): SHA256 single signer module archive path from LSPosed initZygote vs installed client, exclusive UID/package, fail closed; no fixed release cert, Android9 validation pending.
- [State wiring](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_ANDROID_STATE_WIRING.md): same live/replay state, expiry500/2000ms, duplicates do not renew contact, reject counters, snapshot watchdog cannot cancel blocked Binder.
- [Stock RAW](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_ANDROID_STOCK_RAW.md): private callback5, non-BK unpacked vendor buffers not raw CAN/wire UART,2..256 bytes,100ms throttle,64 cache, lossy; BK session required.
- [Tester handoff](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_ANDROID_TESTER_HANDOFF.md): CI50683705185/50683705197 passed, history32KiB, diagnostics retained, raw500ms sampling may miss events.
- [Test markers](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_ANDROID_TEST_MARKERS.md): manual HEX removed, timestamped user markers in bounded log, no new adapter commands.
- [Transport thread](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_ANDROID_TRANSPORT_THREAD.md): HandlerThread single owner, immutable UI snapshot, queued STOP, no hard Binder timeout, firmware watchdog fallback.
### Conclusions
Distinguish stock unpacked data, raw CAN, host UART write and physical LCD response. No validated cabin temperature formula. All CI historical; no new physical tests or firmware changes. Full cross-repository review incomplete.


---

---

## 8. Android field tests and AutoCAN replacement

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/MASTER_REVIEW_ANDROID_FIELD_UK.md)
Source blob: `12acf619e3474d3c6219f0cb0334eac049409ffd`


31 documents fully read. Historical results, not new tests.
### CAN, INFO, state
- [Vehicle state](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_ANDROID_VEHICLE_STATE.md): nine slots, expiry500/2000ms, duplicate rejection, modulo256 gaps not proven UART loss, full wrap ambiguous.
- [Dashboard](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_DASHBOARD.md): engine/trip/body/climate, diagnostics separate, calibration asterisk.
- [Decoded APK](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_DECODED_TEST_APK.md): native INFO 05060080/05060000, nine slots, orientation and physical scaling provisional.
- [Second vehicle test](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_SECOND_VEHICLE_TEST.md): owner FL433 D0=80, FR40 candidate, hatch08 candidate, rear unverified; ACC201 words8000 unavailable,420 D0 FF unavailable, ON zero valid; nine INFO requests no change.
- [INFO counters](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_INFO_COUNTERS.md): eight u32 SWD counters, marker1 events MODE/PREV/NEXT, blocked, installed, attempts, accepted, rejected; no bus ACK.
- [Gate trial](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_INFO_GATE_FIELD_TRIAL.md): remove recurring401 freshness only, retain initial CF and guards; owner no change.
- [Idle return](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_INFO_IDLE_RETURN.md): 20/A8/A0/20, preserve record byte19; all256 D4 values, MANYA inspired not SS proof.
- [Independent payload](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_INFO_INDEPENDENT_PAYLOAD.md): full 28F template, 200/1500 ticks, CF retained. 2026-12-21 ON no switch; valid2070 invalid0 gaps611 stale9 rejected0, six INFO pages null. 400=0024FFFE00480112 avg7.2 range274 avg speed36. B1 stock FD vs expected FC explains missing diagnostic path, not BC failure; exact flashed image unverified.
- [TX snapshot](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_INFO_TX_SNAPSHOT.md): slots13/14 latest accepted low/high28F, not chronological or physical TX.
- [UART diag](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_INFO_UART_DIAG.md): B1 slots9..12 pairs LE u32, rotate500 ticks, queue headroom, independent sequence; historical actual send test absent.
- [UART field test](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_INFO_UART_FIELD_TEST.md): 100/200/2000ms blocked before TX by baseline/busy; replace baseline with documented native bodies; no physical proof.
- [Java keys](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_JAVA_KEYS.md): Java17 core, API28 target,1200 hold/5000 idle/stuck, release-triggered long action, duplicate suppression, cancellation, typed disabled-by-default action router,20008 boundaries; no platform execution.
- [SimpleSoft10501](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_SIMPLESOFT_10501_UART.md): M3_XP02 OpelGeneral packet2, CLOCK FD0506150020, SET FD0506160021, release FD050600000B, ACC ON FD0504000009 OFF FD050401000A, BE SUM16, 200ms repeat. Owner confirms switch/reset, SET candidate INFO equivalent, threshold unknown, UART not CAN. OwnerAutoCan3fffa8c matches.
### Host protocol and migration
- [Replacement audit](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/RAISE_AUTOCAN_REPLACEMENT_AUDIT.md): MT8163 ttyS2 direct, primary ring3072/read2048, boot restart, update request/release coordination, mixed type3/old type1 19200. Preserve system keys/media/ACC/reverse/climate, no concurrent reader, DAC/SELinux/native lifecycle unverified.
- [DEX branch](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/RAISE_FC_DEX_BRANCH_VERIFIED.md): original classes9.dex ParseData unknown FC returns, only12/29/32/40 handled. Supersedes JADX uncertainty, auxiliary decoders still unverified. FYT79/589903 same callback,65827 different38400 protocol, not MT8163 compatibility proof.
- [FC boundary](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/RAISE_FC_EXTENSION_HOST_BOUNDARY.md): mixed callback ack0 no ACK write; 15360 synthetic FC frames lengths1..60, zero payload fails inferred stock parser. Unknown FC main decoder uncertainty superseded by DEX; aux dispatch remains. DE test only, not allocated.
- [Independent parser](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/RAISE_INDEPENDENT_UART_PARSER.md): explicit standard/mixed,64-byte bound,28681 assertions, empty payload mathematically accepted not stock parity, corrupted length recovery needs reset policy.
- [MT8163 integration](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/RAISE_MT8163_INTEGRATION_AUDIT.md): three archived logs1660 chunks35209 bytes817 standard frames all FD090000000000000009, zero mixed, no semantic Raise proof; one SS profile, two logs retrieval failed. MCU service key injection API permission unverified. Outdoor broadcast hcn.air.outdoor_temp extra hcn.air.extra.outdoor_temp.
- [Stock decoder](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/RAISE_STOCK_HOST_DECODER.md): mixed FC40 four doors+trip, old FD40 six doors no trip; FD21 climate, FD27 raw/2-40 ambient, mixed AMB provisional,29/31 unresolved fixed FD; key12 values12/13 reversed old vs mixed; steering raw LE center7744 not degrees.3119 synthetic assertions, no actual cabin/speed/RPM proof.
### Updater transport: adjacent scope, not BC algorithms
- [Bench service](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_BENCH_SERVICE.md): foreground,10min wakelock, explicit confirmation, disconnect barrier, no automatic AutoCAN stop/restart.
- [Fault regression](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_FAULT_REGRESSION.md):11 fake scenarios, corrected mode6 expectation.
- [Final bench audit](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_FINAL_BENCH_AUDIT.md): three sizes21920/27740/28800, PTY RPC/termios tests, physical UART/root/SELinux/power loss unverified.
- [Firmware panel](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_FIRMWARE_PANEL.md): SAF UPG/SHA, integrity not authenticity, no UART.
- [Frame parity](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_FRAME_PARITY.md):800 deterministic vectors vs Python, not physical timing.
- [Native audit](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_NATIVE_AUDIT.md): partial writes/EAGAIN POLLOUT, tcdrain before baud switch, exclusive ownership, kernel stall unverified.
- [Package guard](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_PACKAGE_GUARD.md): owner no fixed size allowlist, bounds/alignment/SHA retained.
- [Python parity](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_PYTHON_PARITY_AUDIT.md): buffered parse before read, progress1s, transfer300s, helper exit/restore checks.
- [Recovery](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_RECOVERY.md): pending SHA, explicit same-image recovery, clear only success+close,10s RPC watchdog, physical recovery unproven.
- [Session parity](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_SESSION_PARITY.md): virtual fragmented loader27740 bytes, identical TX/baud normal path only.
- [UART probe](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_UART_PROBE.md): root/exclusive/termios read-only, no baud change/write.
- [Update guards](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/android/N12_UPDATE_GUARDS.md): deadlines30/5/3s, su destruction not proven root cleanup, no auto resume.
### Boundary
Android directory original 51 documents now reviewed in two batches (20+31). No firmware change. Full cross-repository review remains incomplete; other directories and repositories still need inventory reconciliation.


---

---

## 9. Mazda BK CAN reference

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/MASTER_REVIEW_BK_REFERENCE_UK.md)
Source blob: `e3e57c87d1b0d06b24187dc24c80fb23b9de7d81`


- [Dropbox XLSX](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/DROPBOX_MAZDA3_XLSX.md): 23 IDs, 023/201/265/285/28F/290/291/295/2A0/400/401/420/433/460/4F0/501/50C/511/581/583/58C/591/593. Source periods not target measurement. 50C300ms source vs ~620ms actual SS; 29185 vs87; 292 absent sheet but observed. D4 bit80 not proven DIS enable. 420 D1 0.2m source only, D2 fuel scale unknown. 433 temperature raw/4+4 disputed. 581..593 attribution unknown. Synthetic TXL not measurements. No new transmission.
- [Speed RPM](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_SPEED_RPM.md): 15 stock dispatch entries, no201, 7FF later confirmed no-op. 400 local masks3F/3F/07 vs UART40 D4 mask1F; average speed D1 plus D0 bit0, not instantaneous. UART FC0B40 checksum excludes FC, mode1 2E complement. No confirmed stock16 output.
- [BK reference](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/MAZDA3_BK_2007_CAN_REFERENCE.md): MS19 source IDs, HS distinct. 201 BE RPM D0..1 speed D4..5 /100 pedal D6/2; 8000 unavailable candidate. 26520/40 indicators,28520 ignition/40 key,400 trip,420 D0-40 coolant, D2 delta modulo256 fuel scale disputed. 433 doors side conflicts resolved only where later owner observations exist; D3 masks01 handbrake02 reverse40 high beam candidates. Ambient C2=((D5&3)*64+(D6>>2)+40)&255, C2-100 candidate not calibrated. 2A0 BCD setpoint plus half-degree candidate. HS430 D0*.5% AiM only, 4B0 wheel speeds /100-100,4DA steering (BE-32768)/10, 250 load/timing/TPS/IAT, 205 brake/torque, 20F pressure/speed, 090 yaw/accel; variant caveats. AiM XML39 channels includes7E8 diagnostics, converted DBC invalid DLC9 and endian/multiplex discrepancies; not import-ready. OBD PID0C RPM /4 differs passive201. No target complete DBC.
- [Research index](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/README.md): historical archive pinned8794b5e; links not current qualification, generated listings not semantic closure.
Four documents reviewed, some previously partially read. No firmware changes. Original CAN directory review complete against prior inventory; global audit remains incomplete. Scope excludes tools/launcher and unrelated modules.

---

---

## 10. Stock Raise CAN handlers

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/MASTER_REVIEW_CAN_HANDLERS_UK.md)
Source blob: `8dc361b79f55b7aa9a9805c4abf6563f2d3c4c5f`


Seven documents fully read.
- [086/39E/3F3/482](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_CAN_086_39E_3F3_482.md): 086 raw=((D3<<12)+(D4<<4)+(D5>>4))&FFFF; model!=1 converted=(1E40-10*raw)&FFFF, model1 masks D3&7, updates only raw>2000 then subtract2000; UART29 LE on change, units unverified. 39E D2 bit7 fallback status until433 latch; 3F3 buffer [D4,D3,8+(D6>>4),8+(D6&15),D2,D0&1], EQ31 candidate only. 482 updates settings41 b0 bits3/4 from D1 bits4..5 values2/3, bit2 from D1&0C==8, bits0..1 from ((D1&3)<<1)+(D2>>7) minus1 if1..4; b1 bit7 from D1&C0==80.
- [2A0/79D](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_CAN_2A0_79D.md): early partial BCD recovery, two buffers not independent cabin sensor; later N12_CLIMATE_SOURCE supersedes incomplete formula. 79D status flags, later service97 report resolves GPIO candidate.
- [433/43E/445](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_CAN_433_43E_445.md): 433 high nibble UART40, latch, D3 bit1 status. 43E D4 bits4/5/2/3 -> output7/6/5/4; D4 bit0 OR D5 bit7 ->3; D4 bit1 ->2. 445 UART33=[0,0,f((D1>>5)&3),f((D0>>3)&7),f((D0>>3)&7),f(D0&3)], UART32=[0,0,f((D2>>4)&3),f((D1>>2)&7),f((D1>>2)&7),f(((D1&1)<<1)+(D2>>7))], f(0)=FF otherwise x-1. Duplicated middle channels retained, physical calibration absent.
- [433 dependency](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_CAN_433_FIELD_DEPENDENCY.md): x=(D5&3)*64,y=D6>>2,A=(x+y+40)&255,B=(x+2*y-40)&255. z=(A-40)&255, B=(z+(z&63)-40)&255. 65536 combinations,256 A,128 B, zero conflicting B for A. Not independent cabin sensor.
- [433 trace](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_CAN_433_NUMERIC_TRACE.md): early literal/offset searches no verified reader, incomplete alias analysis; later ambient renderer documents C2 reader. Display text buffer replaces zeros with spaces; not new sensor.
- [470/clock](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_CAN_470_CLOCK.md): (D6>>1)&3 maps0/1/2/3 to00/30/31/08, UART12 change-triggered, voice/BT, not MODE/PREV/NEXT. Early RCC partial evidence superseded by later verified timing.
- [48B settings](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_CAN_48B_SETTINGS.md): UART41 ten-byte staging; D1 high3 -> b0 bits5..7 mapping0:5,1:0,2:1,3:2,4:3,5:4; D1 bits1..3 -> b3 bits4..5 mapping1:1,2:0,3:2,4:3; D1 bit0+D2 bit7 -> b3 bits6..7 mapping1:1,2:2; D2 bits4..6 -> b4 bits5..7 values1..5 minus1; D2 bits2..3 -> b2 bit7 if2; D2 low2 -> b5 bit7 if2; D3 high3 -> b4 bits2..4 values1..5 minus1; D3 bits3..4 -> b7 bit0 1:0,2:1 otherwise retain; D4 bits4..6 -> b7 bits4..6 values1..5 minus1; D4 bits2..3 -> b7 bit7 if2; D5 bits3..5 -> b8 bits6..7 values1..4 minus1. Unmapped fields cleared except retained flag. Physical setting names unknown.
### Boundary
Static historical findings, no new hardware tests or firmware changes. Full cross-repository review incomplete.


---

---

## 11. CAN transport and public captures

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/MASTER_REVIEW_CAN_TRANSPORT_UK.md)
Source blob: `9790767d02a0fb77eee9ece1084022f3d82abdcb`


Six documents fully read.
- [Filter timing](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_CAN_FILTER_TIMING.md): boot selector125, CAN_BTR write2040; nominal selectors500/250/125/100/83/33; early candidate zero ID/mask bank0 FIFO0 32bit enabled, accepts IDE/RTR too; runtime filter and physical rate not measured. Later clock audit supersedes partial timing.
- [RX driver](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_CAN_RX_DRIVER.md): bxCAN mailbox reader and separate 15-entry software dispatcher, standard/extended ID selection, zero ID+handler sentinel, unmatched IDs not forwarded by this routine.
- [RX pipeline](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_CAN_RX_PIPELINE.md): 20-byte record stdID+0 extID+4 IDE+8 RTR+9 DLC+10 data+11 FMI+19. IRQ FIFO0 producer, queue20000810, foreground consumer560 zero fills beyond DLC, dispatch52C, one record per call. No raw UART forwarding. RX FMI not padding.
- [TX driver](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_CAN_TX_DRIVER.md): custom20-byte TX record DLC+8 IDE+9 RTR+10 data+11, conversion246C, queue2000081C, hardware mailbox2324 writes TIR/TDTR/TDLR/TDHR and TXRQ, finite status polling. Stock selector290/291/292/28F at2/4/6/8. Static path not physical delivery or BC response.
- [Full public capture](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_BK_FULL_PUBLIC_CAPTURE_AUDIT.md): 2005 BK manual hatchback, SHA256 3a6f10964c2c6b4917e55f68ebae2179921946ea6669605f7d960b635ddee448, runs47582930640/47583105862, 43438 lines=43311 frames+85 nonframe+42 blank. HS29019 MS14292. MS counts:023/1=544,201/8=1086,265/2=2186,285/3=1087,400/8=1085,401/1=3535,420/8=1086,433/8=1084,460/8=1087,4F3/8=108,4F4/8=108,4FA/3=108,501/3=593,511/3=595. Only201/265/420/433 vary. Seven sessions4441/1453/1331/1665/748/3469/1185, first two unlabeled. RPM raw636..1946, second word15124..19804, speed zero, pedal raw0..57. 265 mask20 and433 mask80 vary; no lighting mapping. 420 coolant raw136..141, D1=9E, D2 cyclic counter:920 zero/158 one/1 two deltas, one wrap. 400 constant0122FFFE0079FFFE. 430 HS only334 frames. No timestamps/loss accounting or exact target calibration.
- [Public evidence](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_BK_PUBLIC_CAPTURE_EVIDENCE.md): earlier selected windows superseded for census by full audit. Independent 2006 StarLine source supports BE RPM, speed/100, 265 20/40/60, 400 avg/10 and range raw; TEMP_OIL label conflicts OEM coolant, 433 D7 temperature formula unverified. 295 DLC7 and2A0 DLC4 absent in 2005 capture, not proof absent on target. Madox torque offset tentative conflicts baseline4000. BL distance/cabin hypotheses not BK validation.
### Boundary
No new physical tests, firmware changes or CAN transmissions. Historical evidence only. Full cross-repository review incomplete.


---

---

## 12. Telemetry and CAN models

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/MASTER_REVIEW_TELEMETRY_UK.md)
Source blob: `36212213b47f368b0baf3b73bf257662f159d091`


Nine additional documents fully read.
- [Source boundary](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_BK_SOURCE_BOUNDARY_REVIEW.md): OEM HS fuel level/distance/injection, MS ambient/RPM/speed/coolant/trip; no numeric IDs in chart. Madox 2006 AU AT, HS4F2 odometer candidate, high beam and binary occupancy; Polish 2007 diesel confirms28F/290/291/400 without radio. Simulator460 D1 A1 vs A0 candidate only, wrong265 DLC. Drive2 inaccessible.
- [Trip crosscheck](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_BK_TRIP_COMPUTER_CROSSCHECK.md): subnebula/Nroach 125kbps, 201 BE RPM/speed100,265 bits5/6,285 bit5,400 four BE words,420 D0 abs(raw-40) flawed, D2 modulo counter conflicting0.1/0.2mL,433 door/handbrake/reverse. 65536 arithmetic tests not calibration. PJCan PDF inaccessible in historical pass.
- [MS crosscheck](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_MS_CAN_TELEMETRY_CROSSCHECK.md): exact15 stock IDs;201/265/295/420/460 absent; OEM confirms signal existence not IDs; no cabin mapping. Prior accept-all candidate.
- [Capability](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_CAPABILITY_MAP.md): 14 functional handlers+7FF BX LR; 3F3->31 confirmed six-byte compare/copy, corrects earlier candidate. 482/48B->41 gated B6/E2. 285 sets latch C4 and ED bit7 if high nibble>=40. UART RX12 entries00/06/07/26/83/84/85/90/97/D9/E0/E2. Earlier ESP recommendation superseded.
- [Strategy](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_ENHANCED_STRATEGY.md): owner-approved revision2 independent N12 application and Android service, original reference/recovery, static bounded C, single TX owner, listen-only bringup, verified TX allowlist, unknown GPIO untouched. No AutoCAN removal until parity/rollback. Historical blockers not current status. No automatic APK builds.
- [ARM probe](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_ARM_TELEMETRY_PROBE.md): 201/420/265 DLC8/8/2,27B state,262252 checks,131072 combinations,210B ARM text, stack16/24/0, no ARM execution, no freshness.
- [433 probe](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_STATUS_PROBE_433.md): 36B state,262275 checks.
- [Extended](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_EXTENDED_PROBE.md): seven IDs201/420/265/433/285/400/460,63B,262356 checks.
- [Host model](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_TELEMETRY_HOST_MODEL.md): synthetic700..702 only,200ms cadence,1000ms freshness, empty queue/stock priority, wrap expiry fix,10183 deterministic checks,300000 randomized assertions historical uncommitted harness, one hour9600 offers/8400 skips,12B assumed wire6.25ms, no actual UART.
### Previously fully read but not yet indexed (13)
- [Body sources](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/N12_BK_BODY_SOURCES.md): independent433/43E timestamps/disagreement, DLC8/6..8,8192 combinations, no inferred trunk; later removed hot path.
- [Dispatch consolidation](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/N12_BK_DISPATCH_CONSOLIDATION.md): compact slot+1/shared freshness,18432 passive and18432 stock acceptance cases,15 handlers,7FF no-op.
- [Door arbitration](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/N12_BK_DOOR_ARBITRATION.md): 433 high nibble last writer,43E D4 bits4/5/2/3->7/6/5/4, D4 bit0 OR D5 bit7->3,D4 bit1->2;433 retains extras,400 bit0 only;32768 combinations.
- [Motion freshness](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/N12_BK_MOTION_FRESHNESS.md):1086 frames201,344 unique,RPM636..1946,speed zero,65536 BE tests, synthetic1388=50km/h not measured.
- [Mixed replay](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/N12_BK_MIXED_REPLAY.md):20000 synthetic records, shared model not original binary, no real timing.
- [Public replay](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/N12_BK_PUBLIC_REPLAY.md):14292 MS frames seven sessions,216 VIN frames zeroed, ordinal ticks.
- [Raw signals](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/N12_BK_RAW_SIGNALS.md):201 second word15124..19804,420 D1=9E,433 D2=08, counter920 zero/158 one/1 two/1 wrap, no new physical semantics.
- [Recovery observer](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/N12_BK_RECOVERY_OBSERVER.md): ordered validated records before release, fault clears,201 no UART writes, no new TX.
- [Replay coverage](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/N12_BK_REPLAY_COVERAGE.md): CI49079521447/49079521493,29088 matching UART bytes public,97634 synthetic, BSS1344/text10114;3535 short401 rejected then corrected.
- [Short401](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/N12_BK_SHORT_401.md): stock zero-fill beyond DLC, CF latch,ED bit6 from D3 bit1; DLC1..8 accepted, absent D3 clears flag, DLC0 rejected conservatively;524288 combinations.
- [Typed snapshot](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/N12_BK_TYPED_SNAPSHOT.md): nine sources, per-source freshness, stale zero/mask, lifecycle RUN/no CAN fault/drop,512 masks.
- [Compact probe](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_BK_COMPACT_PROBE.md): nine IDs,58B state, no initial freshness.
- [Integrated probe](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/can/RAISE_BK_INTEGRATED_PROBE.md):100B state, nine sources, historical prototype.
### Boundary
22 sources indexed here, 9 newly read and 13 previously read. No firmware changes or new tests. Full cross-repository review incomplete.


---

---

## 13. SimpleSoft, climate and SPI

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/MASTER_REVIEW_CLIMATE_SPI_UK.md)
Source blob: `60e12e27872437630e5523b046e7dcd6448741d5`


Partial master review; 11 sources fully read.
- [SimpleSoft firmware discovery](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_SIMPLESOFT_FIRMWARE_DISCOVERY.md): RP5-MZ-002/MZ-SS-06 XP, V2.20.007CYN, K0090, DC20250910. Exact firmware unavailable. Owner updater /simpplesoft/, .UPDE, blocks <=64, unsigned sum, no observed host decryption; 08002000 declaration not proof MCU/base. No cross-flash.
- [Settings mode](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_SIMPLESOFT_SETTINGS_MODE.md): owner long MODE Settings, NEXT page, long NEXT reset, autoexit estimated5–10s; Raise TripComputer label center, left trip field separate; long MODE enter, short MODE exit on release, 10s candidate timeout, PREV-long reset historical policy.
- [Implementation](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_SIMPLESOFT_IMPLEMENTATION.md): historical stage2 NEXT SET D4/D7=28/10, PREV CLOCK=30/08, one frame or2s, 200 ticks, exit A0/00, release-triggered then superseded by live keys. No physical threshold proof.
- [Climate source](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_CLIMATE_SOURCE.md): t=10*(D1>>4)+(D1&15), raw=FE if !(D3&78hex), else (2*t+!!(D2&38hex)) mod256; no stock BCD validation. AMB D0 bit1; 433 C2=((D5&3)*64+(D6>>2)+40) mod256. Positive-only overlay C2=101..149 conservative candidate.
- [Ambient read](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_AMBIENT_READ.md): x=D5&3,y=D6>>2; CD=(64*x+2*y-40) mod256 dependent on C2, not independent sensor. Signed candidate C2-100; stock SPI raw=(2*C2-200) mod256. Fan=max(0,((D3>>3)&15)-1). Airflow code mapping 10/18/08/48/40 to logical1..5; physical labels unknown. Freshness/DLC validation.
- [Signed ambient](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_AMBIENT_SIGNED.md): -20 D8,-10 EC,-1 FE,0 00,+20 28; collision confirmed in SPI arithmetic, not physical CAN LCD. Logical middle segment first slot 2000114B bit0, second bit2, third bit1. Signed layout opt-in unqualified, decimal -9..49 or integer -40..49. 196608 layout cases.
- [Temperature renderer](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_TEMPERATURE_RENDERER.md): raw1..253 glyph indices raw/20,(raw/2)%10,(5*(raw%10))%10; FE blank,00 selectors14/10/11,FF14/12/13 (LO/HI candidates). Table 3F 18 76 7C 59 6D 6F 38 7F 7D 07 4E 5B 18 00 04. No signed handling. 65536 tests.
- [HVAC indicators](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_HVAC_INDICATORS.md): D0 bits6/4/2 -> A1 bits7/2/0; airflow ((D2&5)<<4)|((D3>>4)&8) -> A1 field 10->08,18->18,08->10,48->50,40->40; preserve unknown. Fan segments thresholds1..7. Fan0 retains indicator8.4. 524288 state and1048576 indicator cases, physical symbols unverified.
- [SPI model](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_SPI_MODEL.md): selectors2/5/8 command80 text,3/6/9 command90 indicators,4/7/10 command00 segments, each14-byte payload; bounded TXE/RXNE poll and fault latch, no physical driver.
- [SPI trace](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_SPI_TRACE.md): selector1 command49 aux3 bytes, selector11 reset/no transfer; logical GPIO/delay sequence not physical levels or microseconds. Supersedes unresolved selector1 in earlier model.
- [SPI cadence](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_SPI_CADENCE.md): nominal50ms event,11 events=550ms cycle, mode bit7 inhibit, event coalescing possible. Aux initial 0C0602. Estimated SCK140625Hz assuming PCLK2=36MHz, mode3, 139 bytes/cycle, ideal7.91ms clock-only. Not measured. Corrected UART06 mapping P0 bit5 -> D4 mask10,D7 mask04; bit6 -> D4 mask08,D7 mask10. INFO shares bit6, not bit5.
### Boundary
All tests and static results are historical. SPI destination and physical symbols not established. No firmware change. This is not completion of full cross-repository review.


---

---

## 14. HVAC and LCD composition

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/MASTER_REVIEW_HVAC_COMPOSITION_UK.md)
Source blob: `a2e3b048a76b4002d918917bb839df1668be1383`


12 documents fully read; RAISE_DISPLAY_TX_XREF.md was truncated and not counted.
- [HVAC source](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/RAISE_BK_HVAC_SOURCE_FOLLOWUP.md): OEM MS ambient/PJB, RPM/speed/coolant/IC, no cabin broadcast listed; 295 clutch BK report vs BL defrost, unresolved.
- [2A0 full](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/RAISE_CAN_2A0_CLIMATE_FULL.md): A=200003FC B=20001164; D0 bit6 A1.7/inverse B0.5, bit4 A1.2/B0.3, bit2 A1.0/B0.6; fan max(0,((D3>>3)&15)-1); AMB D0 bit1 selects C2; airflow ((D2&5)<<4)|((D3>>4)&8), codes10/18/08/48/40 -> B1 1..5, unmatched retain; B3/B4 t>=60?t-60:2*t-30+!!(D2&38), modulo256; later climate source closes BA.
- [Climate temperature](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/RAISE_CLIMATE_TEMPERATURE.md): generic old FD21 flags, setpoint raw/2+15 C or raw+60 F, FF unavailable; FD27 raw/2-40. Mixed AMB signedness provisional. Optional second port not confirmed. No actual cabin.
- [TX callers](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/RAISE_CLIMATE_TX_CALLERS.md): fixed FD28 helper real, no established caller after direct/cross-block/pointer scans; not proof of dead code. A->A+4 change candidate maps A1 flags to C7, no UART call.
- [SPI](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/RAISE_DISPLAY_SPI.md): TXE/RXNE polling no timeout, command+14 bytes, GPIO masks04/10/40, raw delay counts not microseconds; later clock report supersedes unknown frequency.
- [Host hook](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/RAISE_DISPLAY_UART_HOST_HOOK.md): LEN15 ID07 12 ASCII padded20; MAZDA 3 BK example FD0F074D415A4441203320424B2020C3; synchronized existing service update guard; old decoder array17 differs.
- [HVAC audit](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/RAISE_HVAC_SENSOR_AND_DISPLAY_AUDIT.md): EATC local cabin/evap/solar/actuator inputs; no validated PID. AMB renderer (2*C2-200)&255 vs BA setpoint; FE/00/FF special; no UART forwarding proven.
- [Gestures](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/RAISE_VEHICLE_STATE_AND_GESTURES.md): historical host model independent snapshots age, no expiry;1200/10000/5000ms proposed, release classification,1042 assertions; long NEXT historical not current desired PREV.
- [Config keys](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_CONFIGURABLE_KEYS.md): opaque IDs<=128, release-confirmed media action, defaults1200/5000/5000, cancellation on missing release/gate loss,20008 boundary cases; historical INFO NEXT reset.
- [Digit model](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_DIGIT_MODEL.md): four slots,262144 cases, preserve unrelated bits, selector10 bit6,11..255 blank, distinct temperature renderer.
- [Composition](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_LCD_COMPOSITION.md): ordered2A0 DLC4/433 DLC8, independent inclusive2000ms freshness policy, seed A1 invalidated on expiry, missing AMB independent, qualified fresh base, no TX.
- [LCD service](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_LCD_SERVICE.md): event EA bit2, EC bit7 alternate inhibits, nominal CAN100ms phases20/40/60/80 for290/291/292/28F; SPI50ms event550ms cycle, joint1100ms; one snapshot per due call, loss resets phases/history, no catchup,110000 ticks4400 CAN/2000 SPI candidates. Historical offline model.
No firmware changes or new physical tests. Full review incomplete. TX_XREF needs separate paginated reading.


---

---

## 15. LCD and INFO addendum

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/MASTER_REVIEW_LCD_ADDENDUM_UK.md)
Source blob: `00fcc50dac998061d0cd4864a67ebd329b0c3ccd`


Partial review, not completion of all repositories. Sources below were fully read in the last two batches.

### Stock behavior
- [N12_CAN_LCD_TEMPLATES](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_CAN_LCD_TEMPLATES.md): cold RAM 28F=8000000000000000, 290=C052616973652054, 291=8765636820202020, 292=0000002000000000. In later captures 292=0000000020000000; do not equate cold templates with runtime. TX record 20 bytes, DLC at +8, payload +11; RX ABI differs. UART00/07 text, 06/26 control, ADC47B4 gated INFO. Complete closure of indirect writers is not established.
- [N12_BK_INFO_WIRE_LIFECYCLE](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_INFO_WIRE_LIFECYCLE.md): custom AutoCAN native INFO body 05 06 00 80 / 05 06 00 00. LEN04 stereo body 04 06 P0 retains previous P1 in the persistent output record; verified static defect, not an established cause of BC failure. D4.bit3 = seen401 ? P1.bit7 : P0.bit6. P0.bit6 also D7.bit4; P0.bit1 MD IN. 401 latch does not establish freshness. ADC MODE gate seen401 && !seen433.
- [N12_BK_INFO_GATES](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_INFO_GATES.md): separate opt-in host gate, default unchanged. Arbitration candidate, not proof of stock behavior.
- [N12_INFO_ONESHOT_FIELD_RESULT](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_INFO_ONESHOT_FIELD_RESULT.md): ON, 205ms actual host release, no competing traced command, LCD no response; host write not CAN delivery. 285=600000, 400=0025FFFE00480114.
- [N12_BK_INFO_BASELINE_TRIAL](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_INFO_BASELINE_TRIAL.md): 20/28/20 candidate only in qualified local mode, label center independent from left trip field; long MODE enter, short MODE exit, 10s timeout. Physical qualification not established by this document.
- [N12_INFO_ONLY_RESTART](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_INFO_ONLY_RESTART.md): trial142 failed BC, greeting leaves lo; isolate INFO, no repeat blind export.
- [N12_BK_PREV_RESET_EVIDENCE](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_PREV_RESET_EVIDENCE.md): local counter five modes, no verified native PREV; no four-forward emulation. RESET only qualified average speed/consumption, receiver behavior not proof of accepted Raise command.

### Gesture and scheduler models
- [N12_BK_FIRMWARE_GESTURES](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_FIRMWARE_GESTURES.md): ADC4 11 MODE,12 PREV,13 NEXT candidates; direction unverified; 1000/5000 test ticks; release actions, neutral after cancel.
- [N12_BK_GESTURE_SHADOW](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_GESTURE_SHADOW.md): diagnostic mailbox latest only, stock UART unchanged.
- [N12_BK_GESTURE_EXCLUSIVE](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_GESTURE_EXCLUSIVE.md): sole ADC4, neutral, 433 and qualified host gate; paired media on release changes hold/repeat semantics, experimental.
- [N12_BK_GESTURE_EDGES](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_GESTURE_EDGES.md): consume new edge once, mailbox diagnostic; 512 synthetic sessions.
- [N12_BK_INFO_PULSE](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_INFO_PULSE.md): NEXT only, high 200 ticks from first authorized candidate, neutral gap100 from low; busy discarded, no wire ACK.
- [N12_BK_INFO_INTEGRATION](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_INFO_INTEGRATION.md): 100 scenarios, UART backpressure, forced phase7 not real cadence.
- [N12_BK_INFO_DEADLINE](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_INFO_DEADLINE.md): 400 ticks to first high and from high to low, all ten initial phases tested; fault cannot guarantee neutral delivery.
- [N12_BK_SCHEDULER_INFO](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_SCHEDULER_INFO.md): synthetic full scheduler with 433/2A0, two high candidates, low after200, starvation fault.
- [N12_BK_INFO_OUTCOMES](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_INFO_OUTCOMES.md): accepted/completed/busy/canceled/expired counters, completed means candidate authorization only.
- [N12_BK_RESET_MODEL](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_RESET_MODEL.md): long hold1500, deadline1800, start400, gap100; abstract RESET, not deployed.
- [N12_SIMPLESOFT_LIVE_KEYS](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_SIMPLESOFT_LIVE_KEYS.md): NEXT/PREV SET/CLOCK on press, retain while held, cap2500, at least one accepted high; integration test migration pending in that historical document.

### Local SPI LCD
- [N12_NUMERIC_SOURCE_CLOSURE](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_NUMERIC_SOURCE_CLOSURE.md): mode0 UART85 hours/minutes; mode1 CAN400 ((D2&63)<<8)|D3; mode2 ((D4&63)<<8)|D5; mode3 ((D6&7)<<8)|D7; mode4 D1, unit D0&1. Thresholds 10000/10000/2000/253. Physical scale not calibrated. Separate SPI renderer, not CAN28F.
- [N12_BK_LOCAL_PAGE](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_LOCAL_PAGE.md): bidirectional local wrap, freshness, 262144 combinations; no receiver page observation.
- [N12_BK_TRIP_PAGE](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_TRIP_PAGE.md): external fresh page observation required for abstract RESET; no producer; 400 cannot establish selected page.
- [N12_BK_NUMERIC_RENDER](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_NUMERIC_RENDER.md): recovered segment masks and leading zero rules, 70144 combinations, physical labels unknown.
- [N12_BK_LOCAL_LCD](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_LOCAL_LCD.md): numeric overlay on qualified base, stale leaves base intact.
- [N12_BK_LOCAL_CLOCK](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_LOCAL_CLOCK.md): valid atomic hour/minute pair differs from stock independent retention; NEXT/PREV local wrap, RESET unexecuted.
- [N12_BK_SCHEDULER_LOCAL](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_SCHEDULER_LOCAL.md): exclusive local vs pulse route, SPI only, clock freshness60000 and blink500/500 engineering settings.
- [N12_BK_SHARED_RENDER](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_SHARED_RENDER.md): shared renderer, 368640 patterns; no measured RAM reduction claimed.
- [N12_BK_SINGLE_SNAPSHOT](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_SINGLE_SNAPSHOT.md): one 74-byte snapshot instead of duplicate, 14080 patterns; object BSS1408/text11406, stack frames88/240 not total.
- [N12_BK_LCD_TEXT_OWNERSHIP](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_LCD_TEXT_OWNERSHIP.md): text-only disable restores current base, preserves INFO/control/climate; empty enabled string blanks; 3328 cases. INFO and control share D4 bit3.

### Conclusion
The local SPI model does not establish OEM LCD switching. Distinguish host write, candidate authorization, enqueue, physical CAN TX and receiver response. Do not repeat trial 142, native short INFO, 292 grouping or steady 50C as new hypotheses. All cited CI results are historical; the deployed build requires separate verification. Firmware unchanged.


---

---

## 16. LCD source review

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/MASTER_REVIEW_LCD_SOURCES_UK.md)
Source blob: `3f93dfe5c710cfe94965c4749c562adcd78a0ba5`


Three documents fully read.
- [Global research](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/MAZDA3_BK_LCD_GLOBAL_RESEARCH.md): OEM ON required, INFO hold>=1.5s rounds clock on release; short INFO advances DIS, CLOCK returns time; reset average consumption/speed. Owner 06 00 80 2000ms clock rounding consistent with INFO, 06 02 80 MD IN rejected. Toronto stock captures C0/C1 first byte, D3 00/22/18 punctuation/context not universal media enum, D4 08 INFO/10 CLOCK/80 event candidate, D7=03. Madox YeYuS corroboration, no separate steering CAN ID. Text C0/87 7+5, alternate85 5+7 report, competing owners cause tearing. OEM view cadence2/60/60/10s, current below5km/h dashes, average reset blank~60s, range refuel threshold~20L. US/Imperial mpg constants235.214583/282.480936. March2005 facelift LCD moved to MS-CAN, earlier chart not identical. LCD I/O check01 CAN,02 peer ACU/EATC/HEC,03 segments,04 TNS physical input. Steering ladder ohms VOL-51..56 VOL+140..154 SCAN286..315 PRESET534..589 MODE985..1080 MUTE1940..2130 released4800..5290; not ADC voltages. Mazda5 38A/3BA/39F sibling only; HS4EA vs4EC cruise trim-specific; 20F brake pressure and205 D2 mask40 candidate; m3scan named PIDs not numeric IDs. No full verified target DBC. Historical proposed short test superseded by later failed trials.
- [Sunrekax](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_DROPBOX_SUNREKAX_COMPARISON.md): Nano idle80 00 00 00 A0 00 00 00, INFO A8 CLOCK B0, INFO2 D0=81; FREE INFO D0=A0 CLOCK=C0; STM32 D1=10 idle/20 INFO CLOCK, INFO2 D1=00 early/10 later. All125kbps elapsed>250ms, Nano/STM28F then290/291, FREE reverse, C0/87. STM idle D1 dynamic10/20/00. UART FD052640006B INFO,8000AB INFO2,20004B CLOCK,00002B release, not Raise equivalence. No separate DIS enable or local401 gate. Source not physical validation.
- [TX cross references](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/RAISE_DISPLAY_TX_XREF.md): all30490 characters reviewed in three contiguous slices. Raw candidate disassembly with repeated windows, not full dataflow. 05FC queue2000081C consumer converts at061C and sends at0626 to40006400; 1084 sends record200004F0 (later identified3F0), after counter>5 UART40 and conditional32/33. 2E0E text fill spaces, 2F6C second text writer copies to SPI2000113A and RAM2000045E max12, NUL->space. 2E60/2FF4 control bit mapping P0 bits5/6->D4 10/08 and D7 04/10, bit7->D7 08, bits0..4->D0 40/20/10/04/02; P1 bit7 latch and modulo5 mode gated CF. 3564 clock validates hours<24/minutes<60. 4E90 scheduler counter2/4/6/8 records290/291/292/28F reset10. 4EE4 event flags consumed individually. 52BC UART67 register snapshot candidate unrelated to BC. Later ABI/scheduler reports supersede early interpretations. No new firmware or physical tests.
Full cross-repository review incomplete.

---

---

## 17. Native trip computer and field captures

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/MASTER_REVIEW_NATIVE_BC_UK.md)
Source blob: `7ee8a4d708e64d2cc04e3db90212727054cf191a`


Seven documents fully read.
- [Open implementations](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_INFO_OPEN_IMPLEMENTATIONS.md): MANYA Nano MCP2515 125kbps,250ms,290/291/28F,20/A8/A0/20, one high NEXT/four reset, C0/85 overlap; chencaidy F072 125kbps ~102ms,20/28/20, immediate UART edges, RX433 only, C0/85, bitfield serialization inferred; NRoach/subnebula100ms one redraw28 then20,28F/290/291 C0/87, falling edge, same lineage. No401 gate in these TX paths. No universal D4 bit80 enable. PJCAN protected images not decrypted. Drive2 inaccessible. Historical Raise cold20/28/20,200/1500 ticks, CF+fresh401, accepted enqueue not bus ACK.
- [SimpleSoft bench](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_SIMPLESOFT_BENCH.md): ceb0bc8 CI51078080999/51078081023/51078081391 passed,292/295 stock,2500 cap, bench only.
- [Capture2](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_SIMPLESOFT_CAPTURE2.md):13961 frames82.693704s20 IDs125kbps, host time/no errors accounting. 28F D4/D7 A0/00=67,20/00=314,28/10=28,30/08=17. Settings9.204345 blank19.564044 Settings23.158479; A0->20 at9.554462/23.624733,20->A0 at19.561166. 291=8720202020200000,292=0000000020000000. 426 each28F/290/291/292 median211.976/211.522/210.806/211.130ms;295/2A0 414 each. CLOCK32.228458..34.141614 ten frames, neutral34.275208,40104->0D33.788317. SET40.588869/43.682629 two frames each,09 then0D. CLOCK45.892553/57.140911/60.885590/74.059326;0D->08 at60.908722. SET series64.943431..71.863345,08/0C and28/2C. 401 counts04:1093,08:498,09:443,0D:433,0C:181,28:14,2C:15 median31.6465ms. Physical gestures not independently timestamped.
- [Gestures](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_SIMPLESOFT_GESTURES.md): long MODE enters Settings while held, NEXT trip, long PREV12/24 Clock, NEXT toggle, PREV Hour Adjust, NEXT increment, PREV minute, NEXT increment, PREV Settings. Short PREV/threshold/exit uncertain.
- [Reset](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_SIMPLESOFT_RESET_CAPTURE.md):5397 frames32.000214s20 IDs; A0/00 35,20/00 86,28/10 42. INFO runs6.727700..6.815008(1),8.327254..10.227853(10),10.450858..10.501803(1),11.528236..12.705674(6),13.735615..16.321163(13),16.667372..16.716978(1),17.595683..19.540551(10). 400 initial0000FFFE00480110 ->0000FFFEFFFE0110 at9.834147 ->00FEFFFEFFFE0110 at15.233781. 40124->AC9.811635,2C->6415.211498. Reset ~1.4–1.5s not exact threshold. Owner long NEXT vs desired Raise long PREV.
- [Raise owner capture](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_RAISE_OWNER_CAPTURE.md):5098 frames29.007412s19 IDs ON, SHA4f16aeeb92bd8f60e1c381b98127af38b7752ed739f0d20147ae667f3cd79f5b. Same four SS28F payloads counts28/89/29/13 median196.6ms. Five short INFO4.824..7.226 no401 change; CLOCK7.816..9.616 ten frames 0C->05 at9.367, later05/01; long INFO22.821..25.243 thirteen frames release25.533,40100 from20.267 then08 at25.537. 400 constant0000FFFE270F0110 290 frames. Mazda/TripComputer text,292 same bytes but97.73 vs SS216ms;295198.18 vs199.47. SS50C51 median618.39ms absent Raise;501/511 cycling vs constant; SS40100/04/24/AC/28/2C/64/20 and two400 changes. CI51082841133/51082841363/51083328905/51083328847 passed. Raw research/captures/raise-20261222-latest.csv and simplesoft-20261222-reset.csv. Sender unknown.
- [Field result](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_TRIPCOMPUTER_FIELD_RESULT.md): V0113 #107 c186b7c UPG27740 SHA fcc9146af5e9f3522c5bfafef0de66dd51b7cf4c6af4278446ac0b6194adfd90, owner successful update/reflash no independent readback. Long MODE on release enters, short exits,10s timeout, NEXT music suppression works, ON native page fails. Preserve working routing. Queue acceptance not physical CAN ACK.
### Conclusion
Matching INFO bytes alone already failed; group292 and isolated50C trials also failed per startup review. Receiver state and sender attribution unresolved. No new firmware changes or physical tests. Full cross-repository review incomplete.


---

---

## 18. PJCAN, INFO and stock buttons

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/MASTER_REVIEW_PJCAN_UK.md)
Source blob: `61c5ee74c356d7897d6f79ce72f757c00e95f5d3`


Part of the wider review; eight documents fully read.
- [N12_PJCAN_INTEGRATION](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_PJCAN_INTEGRATION.md): XOR D4 bit7 on accepted press/release only, seeds20/A0, preserve D7; 200/1500 ticks, gap200. Four CI passed at 2e28888, physical unqualified at document date. Passive PJCAN fields 420/265/433/285/460; restraint polarity unknown, raw temperature controls, 2A0 DLC4 cannot supply PJCAN B4.
- [N12_PJCAN_AUTONOMOUS_EDGES](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_PJCAN_AUTONOMOUS_EDGES.md): field #121 03dae49 failed native page change, 35/35 accepted queue attempts, last A8/A0, no bus ACK. Candidate 20/A8/20 at250 ticks, D7=00, not full PJCAN.
- [N12_PJCAN_INITIAL_STATE](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_PJCAN_INITIAL_STATE.md): owner confirms factory DIS activated and SimpleSoft works. Constructor 80000000A0000003, candidate A0/28/A0 with D7 03/05; clock fallback unverified. #122 software passed, physical not verified in document.
- [N12_PJCAN_LCD_SCHEDULER](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_PJCAN_LCD_SCHEDULER.md): archive periods zero; 250 send timeout, 60000 conditional error backoff, not cadence. Candidate 100-tick foreground 28F then290/291, per-ID accepted ownership, no catchup, INFO >=250 ticks, RESET1000. Not physical proof.
- [N12_INFO_FIELD_FAILURE](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_INFO_FIELD_FAILURE.md): stock selector counter8 sends28F, resets10; 10-tick flag nominal100ms. Queue copies20 bytes, returns1 success,0 full; CI50820932048. Deadline/ABI alone not explanation.
- [N12_INFO_FOREGROUND_OWNER](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_INFO_FOREGROUND_OWNER.md): MANYA-derived foreground independent of stock selector, first neutral accepted before ownership; 250 ticks, NEXT one A8 then A0 then20, RESET four A8 then A0 then20. One queued action, no catchup, release retry20 up to500, partial reset ceiling1250; queue acceptance not physical delivery. Gate CF retained, no recurring401 requirement in this historical candidate.
- [N12_INFO_HOST_TRACE](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_INFO_HOST_TRACE.md): synchronized CanService.sendData success only stream write. 10s passive trace 64 events, CMD06/26/07/85, 200ms native pulse release scheduled after write, profile change guard. Old 9-ID bridge cannot observe28F/401. No invented telemetry.
- [N12_STOCK_KEY_ROUTE](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_STOCK_KEY_ROUTE.md): 470 D6 bits1..2 maps 0/30/31/08, not MODE/PREV/NEXT. Alternate callback47B4 checks CF && !D0, MODE11 sets28F D4 bit3, release clears; otherwise UART12. Indirect callback evidence supersedes direct branch scan; corrected ADC selector4, selector10 telephone/voice, nine tables and43 callbacks. Physical direction still requires verification.
### Conclusions
Do not repeat #121 or native short pulse blindly. Separate source timing, queue authorization, bus transmission and receiver response. PJCAN period unknown; no universal DIS activation command established. Historical CI status not current deployment status. Firmware unchanged.


---

---

## 19. LCD startup and radio presence

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/MASTER_REVIEW_STARTUP_UK.md)
Source blob: `d1580a7a78e8dd1eec0479f8dae5a789134cf96a`


Six documents fully read.
- [50C freshness](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_50C_FRESHNESS.md): independent RX401 age<500 ticks, stop stale/alternate, resume fresh;620 cadence/20 retry/2500 cap unchanged. Experimental not ACC proof.
- [50C trial](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_50C_TRIAL.md): DLC3 110200 stock enqueue every620 ticks, retry20 no catchup, initial401 latch and alternate mode guard. Sender/causality unproven.
- [LCD group trial](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_LCD_GROUP_TRIAL.md): runs51084559575/51084559655/51084559767 passed; six gzip captures, four short device-clock captures0.053..0.202s cannot establish absence. SS43.829/82.694/32s,50C71/134/51 median619.45/619.68/618.39ms. Nearest501110200 251/256 not attribution. Raise vs SS first median next2901.19/1.22,2912.40/3.63,29258.31/7.40ms; SS clock2929.07,reset5.21. 292 within20ms33/159 Raise vs247/271,381/426,151/163 SS. Exact stock292 record at200004DC;200004F0 is3F0 not50C. Group trial ownership only after accepted enqueue, exact pointer/payload, fallback and exit restore. Physical BC failure documented later.
- [Marked cold start](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_MARKED_COLD_START.md): SS501/511/50C554/433/191 vs Raise468/475/0. SS50C median618.101ms. Both501/511 cycle preignition, Raise constant110200/010200 after ON, SS retains cycles. Raise ignition markers22.251/112.360s, SS25.547s. Raise40100 first mode/switch later08, SS00/04/20/24. 28F median215.370 SS vs108.318 Raise mixed phases. Raise first28F6.468s three D4=00 thenA0 at6.770; SS20 before ACC marker8.764. Manual markers/host batching, sender unknown, raw latest not archived in that commit. Group trial failed.
- [Radio power](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_RADIO_POWER_50C.md): BL sheet labels50C0C0100/010200/110200 radio states,300ms BL not BK;511 transitions and58C candidate. BK2005 log501110200/511010200 no50C. OEM DIS DTC U0184 audio,U0164 HVAC,U0181 cluster,U2516 CAN. Radio presence hypothesis not causal proof.
- [Startup trial](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/N12_BK_LCD_STARTUP_TRIAL.md): owner44 50C median623ms first after401,501/511 more SS-like, short INFO still fails401. Candidate first eligible neutral28F D4=20, after150 ticks clear290/291 only Hello, laterA0, rearm gate shutdown; Setting,400tick pre-entry,212tick menu cadence retained. CI141 offline368/public98/host regressions pass, active link236 bytes over6144; GC explicit six hook roots proposed. Historical status, not current build claim.
### Conclusion
Do not repeat grouping or isolated50C as proven fixes. Sender attribution, startup state and native BC response remain unresolved. No new tests or firmware changes. Full cross-repository review incomplete.


---

---

## 20. Stock INFO, digits and SPI

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/MASTER_REVIEW_STOCK_RENDER_UK.md)
Source blob: `9d3254e1d36dffeee65c331a8994c4c34f151d74`


Seven documents fully read. Source V0113 N12 SHA256 263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074, FW_DUMP145308428072.
- [INFO CAN reset](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/RAISE_INFO_CAN_RESET.md): TX record28F at200004A0 DLC+8 data+11, D4 bit3 at200004AF. RX401 handler27E0 sets CF and ED bit6 from D3 bit1. UART06 P1 bit7 press latch CE, gated output. No duration reset branch. Stock selector2/4/6/8 sends290/291/292/28F. OEM US manual short INFO changes page, >1s resets average consumption/speed, not range/current; EU applicability unverified. Later owner SS captures corroborate hold reset.
- [INFO modes](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/RAISE_INFO_DISPLAY_MODES.md): counter C1 modes0..4, mode0 BB/BC hours/minutes, mode1 E8 u16, mode2 D6 u16, mode3 D8 u16, mode4 C8 u8 and C9 indicator. Thresholds10000/10000/2000/253. Local rendering not proof of native receiver page. 433 C2/CD not directly read.
- [Mode control](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/RAISE_INFO_MODE_CONTROL.md): stock06 P1 bit7 increments C1 modulo5 once per press, CE latch, CF gate controls D4 bit3; no decrement or hold reset branch. AutoCAN old12 raw11 MODE,12->88,13->87; mixed12->87,13->88,1200ms long timer for seek, not MODE. Generic MODE long key314 not INFO. Early owner observations superseded by marked SS gestures; no four-pulse PREV assumption.
- [Mode sources](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/RAISE_INFO_MODE_SOURCES.md): CAN400 mode1 ((D2&63)<<8)+D3, mode2 ((D4&63)<<8)+D5, mode3 ((D6&7)<<8)+D7, mode4 D1, indicator D0&1. UART40 D4 mask1F differs from local3F. UART85 P0&7F<24 hours, P1<60 minutes, invalid retains individual old value. All five producers closed.
- [Digits](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/RAISE_DISPLAY_DIGITS.md): LUT3F18767C596D6F387F7D. Helpers16B8/176C base20001148 bits0..6 offsets1,4,6,5,2,0,3 bit4/3 respectively;1C00 base20001156 offsets2.0,3.3,0.4,0.3,2.2,2.1,2.3;1C7C offsets1.0,2.4,0.1,0.0,1.2,1.1,1.3. Selector>9 clears except10 retains one segment;15 blank. Physical locations unknown.
- [Segment transport](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/RAISE_SEGMENT_TRANSPORT.md): selector2/5/8 buffer2000113A cmd80,3/6/9 buffer20001156 cmd90,4/7/10 buffer20001148 cmd00; 14-byte buffers, common41A4 GPIOA byte loop. Selector1 separate, >10 reset. Later SPI trace closes unresolved blocks. Not CAN TX or proof of physical destination.
- [SPI init](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/display/RAISE_SPI_INITIALIZATION.md): GPIOA masks20/80/40/10/04; SPI1 base40013000, CR1 reset assumption033F then037F, master8bit MSB mode3 software NSS PCLK/256, CRC polynomial7, preserved CRC bits. Later cadence report estimates140625Hz, not measured. Exact physical pins/controller unverified.
### Conclusion
Local five-mode counter, SPI segments and native CAN display feedback are distinct. No new firmware changes or tests. Full cross-repository review incomplete.


---

---

## 21. CAN clocks and interrupts

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/hardware/MASTER_REVIEW_CAN_CLOCK_IRQ_UK.md)
Source blob: `76ad1df701d79ffb43d2346fe8c1b346e922fe15`


- [Clock](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/hardware/RAISE_CLOCK_CAN_TIMING_VERIFIED.md): HSE24MHz /2 *3=36MHz SYSCLK, APB1 18MHz APB2 36MHz, fallback4MHz not fully traced. BTR003C0007, prescaler8, BS1=13 BS2=4 SJW1,125kbps sample77.78%. Bank0 zero ID/mask FIFO0 32bit initial accept-all, runtime not proven. TIM4 PSC359 ARR99 nominal1ms, coalescing. USART BRR753 calculated.
- [Init](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/hardware/RAISE_N12_INIT_BOUNDARY.md): CAN40006400 USART140013800 TIM440000800; bounded init/sleep handshake, silent-only candidate, no unknown GPIO or TX. Historical mock limitations.
- [IRQ](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/hardware/RAISE_N12_IRQ_AUDIT.md): CAN TX/RX0/RX1/SCE53/54/55/56, TIM4 30 USART1 37, vector index IRQ+16; RX0 offset2178 SCE2264 TIM448C8 UART4C50 structural candidates. IRQ20 USB_HP not CAN. Four priority bits.
- [Checkpoint](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/hardware/RAISE_N12_OFFLINE_CHECKPOINT.md): historical CI47801290020/47801600328/47773405792 success; logs not inspected, index failure followed by success. G435 family map not exact identity; later physical backup identifies G432 reference.
- [Semantics](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/hardware/RAISE_N12_REGISTER_SEMANTICS.md): SDK CAN init clears sleep, FIFO release OR vs direct write candidate, flag clear direct, TXE/timer semantics pending at that checkpoint. CI47885753216/47885929890/47885929917 mocks only.
- [MCU](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/hardware/RAISE_N32_MCU_IDENTIFICATION.md): SDK fingerprints N32G43x/L40x/L43x, RCC masks and GPIO layout distinguish STM32F1; SPI PA5/7 AF0, PA6 output not MISO, physical roles unknown. Later exact reference identification supersedes family-only status.
- [UART](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/hardware/RAISE_N32_UART_DRIVER.md): initialized RAM20000506=19200, USART1 PA9/10 AF4, RX pull-up, 8N1 no flow control, RXDNE0525, IRQ37; SDK divider match, runtime baud writes not established here. CAN driver offsets1FA4/208C/21D4/2324/23C8.
- [Vehicle outputs](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/hardware/RAISE_VEHICLE_OUTPUT_PATHS.md): 433 D3 bit1 -> EB2,39E D2 bit7 fallback before433,79D D0 bit2 -> EB2 and immediate PC13 gated EC7; 285 high nibble>=4 -> ED7,401 D3 bit1 -> ED6 distinct. PB0 set on41st invocation after counter40, clear immediate; other writers exist. No physical ACC/reverse mapping or polarity established. 524288 narrow flag assertions historical. Do not inject79D. No PCB/pinout research performed in this review.
Eight documents fully reviewed. No new tests or firmware changes. Scope limited to CAN and relevant peripheral behavior; full audit incomplete.

---

---

## 22. UART service and AVR

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/protocol/MASTER_REVIEW_SERVICE_AVR_UK.md)
Source blob: `ab23724c4ec4fb402bf0c0ba4adbeb492c4ace69`


- [First vehicle](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/protocol/N12_FIRST_BK_VEHICLE_TEST.md): 2219 valid reports, 3 sequence gaps, zero invalid/stale/duplicates/rejected. Stationary engine running; 201 RPM word03DE->0636, second around4000; 420 D0 4D->5A, D2–3 wrap at00FF. Observed201/420/433/285/2A0/295, no positive evidence265/400/460 in export. 2500ms freshness trial not bus period. Custom LCD works, INFO fails. Log retention262144 chars, visible32768, bounded change log not raw capture.
- [Owner AutoCAN](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/protocol/OWNER_AUTOCAN_FIELD.md): APK1.0.1.20260206 SHA256 2cbf0c096d4d93d12d2adb45bf39032c4bd0ff1a64a141b238d9d20d38f85f82; Binder transactions1–4 matched. UPG success reported, MODE suppression works, BC fails, tester connection fails, door exception every6s type unknown. Historical failure superseded by later bridge tests.
- [Service](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/protocol/RAISE_SERVICE_COMMANDS.md): 90/ D9 service responses69 contain version and candidate metadata, not generic CAN RX. 97 flags later traced in separate audit; not proven raw sniffer. Guarded reset path software reset, bootloader absent, exact marker semantics unknown. Do not invoke live.
- [UART commands](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/protocol/RAISE_UART_COMMANDS.md): 12 entries 00 text clear,06 keys,07 text,26 flags,83 vehicle settings,84 EQ,85 clock,90 request, E0 candidate no-op, E2 model,97/D9 service. 85 hour P0&7F<24 minute<60, 90 P0=31 returns6-byte EQ; E2 stores model and flag. FD additive sum, INFO press FD050600808B release FD050600000B. Clock10:17 example FD05850A11A2 (corrected checksum: original A5 erroneous). EQ FD049031C2 (corrected original C5). No symmetry assumed.
- [AVR](https://github.com/14vvp93/mt8163_canbus/blob/main/research/avr/ANALYSIS.md): CI50831642752, binary SHA256 2a29efa886d90de7884ba745837a19c85493afc3861b8037cb86c164b1142130; >=251ms 290/291/28F, neutral80000000A0000000, clock C0000000B0000000, INFO A0000000A8000000. Static not vehicle capture. Raise P0 bits0..4 -> D0 masks40/20/10/04/02; bit5 D4 10 D7 04, bit6 D4 08 D7 10, bit7 D7 08; P1 bit7 overrides gated D4 08. 06 02 80 physically MD IN, rejected; 06 00 80 long rounded clock consistent with OEM INFO. Do not repeat. Later short INFO and exact SS frame trials failed.
No new firmware or physical experiments. Five full documents reviewed; cross-repository audit incomplete.

---

---

## 23. CAN–UART telemetry

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/protocol/MASTER_REVIEW_UART_UK.md)
Source blob: `83a93cfbbb8b24479fe2d121bbaf4d5fc80d3cfa`


Ten documents fully read as part of the wider review.
- [Trip sentinel audit](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/protocol/RAISE_BK_TRIP_UART_SENTINEL_AUDIT.md): external 2005 BK 400=0122FFFE0079FFFE, 1085 identical frames. Computed FC0B400122FFFE007907FEE9, not physical UART. AutoCAN 34mph,6553.4 current,12.1 average,2046 range. D0 bit0 units, D1 speed, D4 mask1F,D6 mask07. Internal consumption mask3FFF differs from UART. FFFE and07FE collapse in range, no universal sentinel established.
- [Native protocol](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/protocol/RAISE_NATIVE_UART_PROTOCOL.md): independent draft COBS/CRC16 CCITT-FALSE, LE, version1, sequence u16, payload<=48, max wire57, HELLO negotiation, CAN sample10 and diagnostics11, passive only, cap50 samples/s, 19200 8N1. Not stock or deployed.
- [Passive observer ABI](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/protocol/RAISE_PASSIVE_OBSERVER_ABI.md): before dispatch at08002D26, original08002CAC; 24-byte wrapper,210-byte probe,27-byte state,48 additional stack bytes excluding scheduler/IRQ. Historical unlinked feasibility, not allocated memory.
- [Scheduler](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/protocol/RAISE_SCHEDULER_AND_QUEUE_AUDIT.md): foreground periodic flags coalesce, CAN RX/TX and UART RX/TX; CAN rings512 each,20-byte record+prefix,24 records max; UART512/256. TIM4 thresholds2/5/10/50/100/200/500/1000, nominal1ms established in later clock audit. No measured jitter.
- [Service97](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/protocol/RAISE_SERVICE_97_CAN_RX_XREF.md): CAN79D D0 bits0/1/2/6 map status flags, bit2 GPIO PC13 candidate; service97/99/9A distinct buffers, not raw CAN forwarding. Do not issue service commands.
- [Service9A](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/protocol/RAISE_SERVICE_9A_ADC.md): local ADC channels4 and10, nine-byte payload, channel4 bytes3..5, channel10 bytes0..2, marker1 then BE result; bytes6..8 unknown. Not battery voltage or cabin temp proof.
- [Framing audit](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/protocol/RAISE_TELEMETRY_UART_FRAMING_AUDIT.md): mixed parser ambiguity demonstrated by synthetic FD0BDE0000E90000000000D2, both fixed and length checksum valid. Arbitrary FD may be interpreted as climate. DE not allocated. Distinct negotiated namespace needed.
- [UART queue](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/protocol/RAISE_UART_QUEUE_CAPACITY.md): RX512 TX256 (not1024), length prefix, empty slot, success1/full0, synchronous TXE/TC polling,64-byte local TX frame buffer. 12-byte frame at5Hz=60B/s or3.125% nominal line budget, not measured spare capacity.
- [UART RX](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/protocol/RAISE_UART_RX_STATE_MACHINE.md): USART1 IRQ37, FD LEN CMD DATA SUM, LEN=N+3, checksum excludes header, valid queue only. Zero payload not established, no explicit bound in recovered states; separate raw recognizer unknown, do not exercise. Default selector2.
- [UART TX](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/protocol/RAISE_UART_TX_PROFILES.md): selector1 2E ID N DATA ~(ID+N+S); selector2 flag B6 nonzero FD LEN ID DATA SUM; flag zero ID28 fixed FD DATA S; IDs11/12/32/40/7D/24/41/33/29 FC; others length FD. E2 changes format flag, not baud. No generic raw CAN access.
### Conclusions
Preserve stock priority, passive observation outside IRQ, explicit profile and freshness. Do not equate UART transformed trip values with raw CAN. All results historical/static unless specified; no firmware modifications. Full cross-repository review incomplete.


---

---

## 24. IAP and UPG

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/MASTER_REVIEW_IAP_UK.md)
Source blob: `c579112beba17f1853bdc0ff06f4adbbde0ef09e`


- [Boundary](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_IAP_BOUNDARY.md): marker61 reset, startup compares6, journal overlap; RCC helper not protection check, program result ignored.
- [Control flow](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_IAP_CONTROL_FLOW.md): 2816 state/event cases,25 active, six repeats,116 erase addresses step1024 not geometry. Delayed countdown8 does not recheck marker; MSP mask only, no full image validation. Five failed writes can fall through to received sum/length success;128 synthetic cases. Bound116KiB after intermediate write, final bypass.
- [TX](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_IAP_TX.md): 69 handshake/request/error/progress/version, 7D seven current/shadow fields, 99/9A/97 service,67 RCC+24. Shadow updated before queue; no arbitrary flash export. 128 change masks both phases and60 single-byte changes.
- [Version](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_IAP_VERSION_METADATA.md): app reads08001000 length clamp31, selector86, no authentication inference.
- [UPG metadata](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_UPG_METADATA.md): historical codec ambiguity superseded by loader audit; 128 masks tested, no new VW/Toyota samples.
- [Host compatibility](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_UPDATER_HOST_COMPATIBILITY.md): current APK selector02 matches loader, archived APK08 differs; BE24 offset,64-byte block, no explicit arraycopy bounds.
- [Field entry](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_FIELD_IAP_ENTRY_FAILURE.md): initial 2E handshake timed out, stock FC continued. Raw recognizer confirmed in CI50798441591; owner V0112 physical entry19200->38400, earlier high-bit stripped version selectors superseded by Python capture.
- [Python field](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_PYTHON_IAP_FIELD.md): actual valid86/87 replies, earlier06/07 corruption, physical loader entry confirmed not transfer.
- [Update guide](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_PYTHON_UPDATE_GUIDE.md): #107 actual27740 bytes SHA fcc9146af5e9f3522c5bfafef0de66dd51b7cf4c6af4278446ac0b6194adfd90, old27484-only check rejected before UART; 4ecacc0 supports both known lengths. Later owner update success reported separately, no independent readback.
- [Stock IAP](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_STOCK_IAP_REVERSE.md): loader10240 SHA8857c668574ec68f1119850e5e3514eb5727a54f7f114fb7793fa81abf52dd50, app21788. Header128 transformed sum excluding29 equals29; key28, identity OR mask56 required matches, payload BE32 length/sum. Mazda popcount295/permutation39/key180/check119/sum238, payload sum2108935. Not cryptographic authentication in inspected path. 32768 mask cases. Loader equality to owner established later.
- [Host state](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/RAISE_IAP_STATE_MACHINE.md): archived APK886091 SHA86ab50bd0752ed3b19ffa65d2afb809b4fc5305e0b5e2dd91ecd26e590cd40da selector08, 81 ready/82 reject/83 progress/84 error/85 completion/86/87 versions. 400ms initial retry40,5000ms normal; no generic readback.
- [Transfer limits](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/RAISE_UPDATER_TRANSFER_LIMITS.md): BE24 file offsets, no 64KiB host limit, N+4 wraps at252..255,251 arithmetic only; ignored file-load boolean, no explicit bounds before copy.
- [Header integrity](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/RAISE_UPG_HEADER_INTEGRITY.md): early CRC screening negative, Mazda/VW second64-byte block bijective substitution21 distinct values, later loader resolves integrity; linear8677 entries489 branch candidates not CFG.
Adjacent recovery scope retained only as CANBOX firmware compatibility context. No new tests, writes or firmware changes. Cross-repository audit incomplete.

---

---

## 25. Buttons, transport and recovery

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/MASTER_REVIEW_KEY_TRANSPORT_UK.md)
Source blob: `180b7bb6262f1c4b9ae39bce6747ae9b4b2eeebe`


- N12_ADC_PIN_DIAGNOSTICS: ADC4 PA3/ADC10 PB1 candidate from GPIO masks and G435 reference, not connector proof. Normal sample selector5/service7. UART9A triplets channel10 then4 in payload, actual acquisition4 then10, flags1 not freshness, tail3 unknown. Service not passive.
- N12_BK_CORE_PROFILE: core-only removes integrated experimental gesture/local numeric, retains stock arbitration and passive state. Same compile flag across TUs. Historical BSS1408/text12242 full.
- N12_BK_HANDOFF: CI49780737700/49780737665, full/core BSS1408/1344 text12242/10782, step88/112 lifecycle160/152 recovery32/48 static frames. 14292 public frames8701 observed5591 outside3535 short401; 338670 identical trace bytes. Historical missing backup superseded. No maximum stack claim.
- N12_FOREGROUND_RECOVERY: one owner, bounded pending batch, expiry before retry, CAN loss invalidates state, preserve published bytes, RX gap separate LINK fault, fresh rearm neutral proposed. Historical scheduler policy superseded where later changed.
- N12_INDIRECT_KEY_DISPLAY: dispatcher52C RAM20000574, UART CE4 RAM2000050C, indirect3DB8->47B4 39 callbacks. Correction nine tables selector4 not5,10 voice/phone. SPI numeric1900 distinct CAN LCD.
- N12_KEY_MUX_TIMER: CAN CB/CC separate ADC D1..D4 shared pair; second channel can overwrite held MODE, release may leave INFO bit set in isolated callback. Timer F0 initially zero F4=08006AFD, 437C emits UART12 [raw,02], reload20 ticks nominal200ms; no initial arming found.
- N12_MAZDA_SWC_SOURCE: 470 only00/30/31/08, no MODE/PREV/NEXT. OEM resistance ranges51–56/140–154/286–315/534–589/985–1080/1940–2130/4800–5290 fit ideal 1k pull-up 12-bit ADC selector4 bins. Actual wiring and resistor unknown.
- N12_OBSERVER_SITE_AUDIT: call08002D26 return08002D2A, stock consumer32B, 20B record, 131072 combinations; passive rejects IDE/RTR/wrong DLC, stock dispatcher does not. Original max uniform run17B identity data; no in-image placement then, later extension supersedes historical gate.
- N12_QUALIFIED_KEYS: six resolved F0..F7 references no initial arming, 533 contexts300 unknown-only sites. Optional level arbitration and additive INFO bit, no physical release guarantee.
- N12_STARTUP_ACTIVATION: four enable readback fault mocks, IRQ remains masked on mismatch, no guarantee disable succeeds.
- N12_STOCK_TRANSPORT: FD LEN4..63 payload1..60, 15360 valid combinations,196 invalid lengths, ring128/127 usable, atomic batch<=7 messages <=98B historical scratch later reduced. No physical completion guarantee.
No new firmware or physical tests. Some documents may overlap earlier foundations package; do not increment unique count until ledger reconciliation.

---

---

## 26. CAN runtime reliability

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/MASTER_REVIEW_RELIABILITY_UK.md)
Source blob: `2ee98de985cec7b7961e775897a31045b90d893d`


- [Endurance](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_BK_ENDURANCE.md): 256 sessions,512000 scheduler calls, invalid ADC>4095 cannot refresh, synthetic overflow and wrap.
- [Lifecycle loss](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_BK_LIFECYCLE_LOSS.md): 86 combined fault cases; preflight all entries before retry, discard unpublished output, preserve published TX, invalidate snapshot and partial RX.
- [Long session](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_BK_LONG_SESSION.md): half-range expiry prevents stale resurrection, climate2000 ticks, clock60000, CAN cursor2000; neutral rearm after gesture expiry; 512 masks,670767 integrated checks, BSS1408/text12002/step88 historical object.
- [Load](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_CORE_LOAD_AUDIT.md):10000 steps,40000 CAN/160000 UART/20000 ADC synthetic, combined fault preflight; not throughput measurement.
- [Deferral](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_SCHEDULER_DEFERRAL.md): RX proceeds under retained TX, one ADC/channel/tick, optional event timeout zero disabled, no catchup.
- [Freshness](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_SCHEDULER_FRESHNESS.md): session generation resets cadence, base timestamp and ADC tick checks, half-range contract; later combined fault policy supersedes ordering.
- [Stock service](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_STOCK_SERVICE_MODEL.md): initial selector2 at20000504, zero previous records, events4F56/4F68/4F8C; UART31/40/41/29/32/33; 3F0 request only, 105C branch unresolved, max7 messages.
- [Stock state](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_STOCK_STATE_MODEL.md): shared UART40 for400/433/43E, 39E fallback before433, 400 D4 mask3F local/1F UART,393216 status cases; historical safe DLC restrictions.
- [Remaining state](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_STOCK_STATE_REMAINING.md):15 dispatch IDs represented,086 modulo65536(7744-10*raw), selector1 subtract8192 only above threshold, physical units unknown;2A0 FE sentinel;131072 cases.
- [Batch stack](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_UART_BATCH_STACK.md):98->14 byte scratch, validate capacity before single publish,65536 cases; no measured latency.
- [Root UART](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_UART_TRANSPORT.md): TIOCEXCL, proc fd checks, termios restore normal EOF; historical unpackaged helper, timeout/SELinux pending.
- [Key silence](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_RESOURCE_KEY_SILENCE.md): optional timeout zero disabled, global fault not guaranteed release, explicit rearm, no calibrated cadence.
Historical offline evidence only. No new firmware, physical tests or CI execution. Full audit incomplete.

---

---

## 27. Residual audit and Mazda6

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/MASTER_REVIEW_RESIDUAL_REFERENCE_UK.md)
Source blob: `e3c5f9bdc1709c732141e211dc6433aa19d7d79f`


- N12_RESIDUAL_RUN13: 19272 code candidates +1208 literal gap bytes, 240 remaining of20720,98.84% classification only. AC8 mode1 retry phase1..3 threshold100, exception7D; mode2 64B stack buffer, no established length guard.
- N12_RESIDUAL_RUN14: remaining240=190 zero fill+16 self-loop+18 wrapper+16 copy routine; all classified, not semantic closure. AC8 arguments10 scheduled/0 foreground support nominal100ms retries. Stock CAN RX/TX512 each, UART RX512/TX256, not frame capacities.
- N12_REVISION_EVIDENCE: pinned reference V0113 full SHA7bcba9bae9c3d0adfd806d4c6a104c510f9179e56b891ad8d7e08fcd4e92bc0a, tags offsets4001/7B74; owner SRAM V0112 and matching debug IDs support family not exact part.
- N12_STOCK_DEFECT_AUDIT: triage metrics not proof of defects.
- N12_STORAGE_JOURNAL and RAISE_FLASH_PERSISTENCE: 64 slots stride64, programmed52 bytes, four compared bytes, markers5A5A5A5A/A5A5A5A5, sum first48, descending valid scan. UART84 save caller34FE. Journal overlaps update marker at slot32, preserve; no physical power-loss proof.
- RAISE_FLASH_READ_XREF: fixed metadata read paths and journal copy, not arbitrary CAN or flash export.
- N12_OFFLINE_CONSOLIDATION: historical BSS1244/text9502, step256->112 ADC128->56 LCD288->152 UART144->56 static frames, not maximum stack. Later physical backup supersedes missing-backup note.
- N12_FIRST_UART_WRITE: owner27484-byte update stalled offset128 without ACK; resumed FF ACK, loader85 success reported, no independent flash readback.
- N12_MAZDA6_REFERENCE_AUDIT: GH 423 speed raw/RPM BE2..3 /4/coolant D4-40, not BK verified;39E reverse candidate. GH 290 C0/29187 padded20/2920000000020000000, 100ms burst20ms spacing, clock28F D4=10 D7=04/10/08,40104 clock ACK not INFO. GH ADC measured ~991ohm, thresholds100/336/716/1200/1781/2435/3128, min of channels, not BK qualification. GH custom UART31 namespace incompatible by assumption; Flyaudio Binder9/5/6 not MT8163. GH TPMS active720/728 not BK scope. Reference code partial UART enqueue and pulse counter advancing on failed CAN enqueue are cautions. External repo review is historical and not a new exhaustive source audit.
Ten documents read, no new hardware or firmware work. Unique global count pending reconciliation.

---

---

## 28. CAN, ADC and UART runtime

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/MASTER_REVIEW_RUNTIME_UK.md)
Source blob: `7445ed630a702baec941c18c5e93ca9cbd3a8b2b`


- [Adapter](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_ADAPTER_MODEL.md): qualified base A1, ordered CAN, loss clears protocol/ADC/display history retains text; ADC priority proposed not stock.
- [ADC model](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_ADC_KEYS_MODEL.md): selectors4/10, 8192 classifications; marker1 tick5, phase2 tick15, marker2 tick115 repeat10; replacement next stable sample; callback not UART repeat.
- [ADC state](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_ADC_KEY_STATE.md): nine tables, **39 callback pointers** (7*4+7+4), corrects earlier 43. Selector4 bins 3087..4095 idle,2464..3086 raw16,1823..2463 11,1219..1822 12,752..1218 13,380..751 14,112..379 15,0..111 idle. Selector10 bins3495..4095 idle,2813..3494 31,1932..2812 30,713..1931 08,0..712 idle. Assumed12bit; no voltage/pin proof. Nominal10ms sampling.
- [Key routing](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_BK_KEY_ROUTING_REGRESSION.md): 470 raw00/30/31/08, ADC4 raw11..16, CF&&!D0 MODE route; old DLC4 restriction superseded by short401 audit. 240 conversions each, no duplicate press; level policy differs from stock.
- [Ring](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_CAN_RING_COPY.md): SPSC direct unpublished slot, borrowed consumer, invalid IDE/RTR/DLC rejected,131072 combinations, stack56 vs144 B, BSS1232; not total stack.
- [FIFO](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_FIFO_UART_COMPLETION.md): FOVR0 bit4 observed loss episode, FULL alone not loss; UART empty ring AND TC bit6, TXE insufficient; W1C physical unverified.
- [Scheduler](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_FOREGROUND_SCHEDULER.md): 4 CAN/16 UART bytes, max1 request, one sample/channel and event, CAN backlog can starve LCD; coalescing no catchup, proposed.
- [Key policy](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_KEY_SOURCE_POLICY.md): explicit CAN470/ADC4/ADC10 mask, merge duplicates, release then handoff, priority CAN/ADC4/ADC10; 2304 overlap cases; no inferred source, gate closure cancels held MODE until release.
- [Snapshot](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_LCD_SNAPSHOT_STORAGE.md): direct output,6656 shared implementation comparisons, independent110000 tick regression; step176 vs256 B, text9006 vs9398 B historical.
- [Lifecycle](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_LIFECYCLE.md): STOPPED/SYNC/RUN/FAULT or DRAIN/STOPPED; explicit boundary, TC drain, no forced truncation.
- [Events](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_LIFECYCLE_EVENTS.md): RUN gates, UART gap LINK fault proposed, drain WAIT/IDLE/EXPIRED no reset authorization.
- [CAN model](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_STOCK_CAN_MODEL.md): 445 UART33 then32,3F3 staging31,482/48B preserve bits;65536/327680 cases, not binary differential.
- [UART model](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_STOCK_UART_MODEL.md): mode1 2E complement, mode2 FC/FD, special28 fixed; explicit profile, <=60 payload,62464 cases, zero length model only.
Historical offline models, no new physical tests or firmware changes. Full audit incomplete.

---

---

## 29. Static analysis

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/MASTER_REVIEW_STATIC_RUNS_UK.md)
Source blob: `3219a46e614a5a0c3d8916f65e453949c71048fa`


- N12_CONSOLIDATED_AUDIT: run48904234964, reset marker61 at0801F800, journal overlap; 27 RX/39 TX sites, no loader in historical source.
- N12_CONSOLIDATED_RUN12: run48909725453,19272/20720 candidate bytes93.01%,212 seeds7837 starts50 shared300 unknown-only9 indirect. CF0 parser FD LEN-3, additive checksum, no proven append bounds. ADC midpoint and idle3422/3803.
- N12_CROSS_IMAGE_EXTENT: Mazda21788 vs VW95868 app bytes base08002800, same reset vector0800295D, SP200026A8 vs200030D8. 63/82 vector words match; not shared loader proof. Foreign image not transferable. 46 candidate pages not allocation.
- N12_FULL_ANALYSIS_RUN2: run48864178385,39 callbacks,7789 candidates; C2 producer283A readers149E/25C8, CD producer283E no resolved reader; automatic47B4 false negative.
- N12_FULL_ANALYSIS_RUN3: run48867071583,1033 RAM199 peripheral17 system contexts,47B4 write4816, UART83 CAN489/480/49A DLC8 settings not LCD.
- N12_FULL_ANALYSIS_RUN4: run48868804485,508 contexts1356 RAM427 peripheral492 unknown-only; aux read425E no writer; timer one slot not256.
- N12_FULL_ANALYSIS_RUN5: run48871302457,532 contexts490 calls; ADC phase countdown5/10/100/10, marker1 then2, changed key releases previous; nominal10ms sample.
- N12_PROTOCOL_AUDIT_PACKAGE: run48874964041,192 stack sites classified,300 unknown-only,27 dispatch handlers; R0 loads not automatically payload offsets.
- N12_PROTOCOL_SEMANTICS_RUN7: run48877264232,445 UART33/32 six-byte change records duplicate middle fields F(0)=FF else x-1; 482/48B settings masks physical labels unknown;43E D4 bits4/5/2/3->7/6/5/4, bit3 D4.0 OR D5.7, bit2 D4.1. 401 D3.1->status6 plus presence. 85 independent hour/min validation, E0/7FF no-op.
- N12_TX_AUDIT_PACKAGE: run8 failed missing4804, corrected branch traversal, run9 succeeded. Preserve failed evidence, not hardware fault.
- N12_TX_SEMANTICS_RUN9: run48884886183,39 TX sites, mode1 2E complement sum, mode2 FD/FC additive excluding header; special28 fixed FD when flag0, FC types11/12/32/40/7D/24/41/33/29. CAN builder std<800 else ext, no DLC validation. Periodic gating not physical timing.
All eleven read. Historical claims superseded by later physical backup and integration reports where applicable. No new firmware or physical tests. Unique count pending reconciliation.

---

---

## 30. Updater and stock image boundaries

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/MASTER_REVIEW_UPDATER_BOUNDARY_UK.md)
Source blob: `21ba6a18442557532d7724f1f32ebd4cfbd0ae6e`


Six documents read:
- N12_ANDROID_UPDATER: Java phase1 bounded reads, drained writes, exclusive UART, explicit resume, SHA and coverage; historical no UI superseded.
- RAISE_ANDROID_UPDATER: archived APK SHA86ab50bd0752ed3b19ffa65d2afb809b4fc5305e0b5e2dd91ecd26e590cd40da; 4096-byte file reads, unchanged UPG payload, adapter-directed BE24 offset and length, complement checksum excludes header. Historical ttyMT1 branch vs later actual ttyS2 evidence; 38400 update distinct from19200 runtime. No host authentication identified.
- RAISE_AUTOUPDATE_ENTRYPOINT: AutoUpdate delegates com.hcn.canupgrade.AutoCanUpgradeActivity, separate com.hcn.mcuupgrade. No codec in traced delegation.
- N12_FULL_REVERSE_PLAN: original21916 bytes SHA263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074; initialized RAM1524 from433 compressed bytes. Initial3618 candidate starts later7769, then later runs supersede. Cold A1/CF/mode zero, aux0C0602. No automatic runtime reseed. ADC source correction selector4.
- RAISE_FULL_IMAGE_REVIEW: 343 blocks roundtrip; embedded VW identity not selected baud. Climate routine1E08 compares/copies and maps status, no direct UART TX; CD consumer unresolved. CAN consumer560 zero fills and calls52C, later observer confirmed. Early header unknown superseded by metadata studies.
- N12_RECOVERY_DECISION: historical candidate MCU shortlist and unknown loader superseded by owner backup and reference evidence; restore remains unverified. UPG not complete backup.
Scope decision: remaining purely SWD/RDP/PCB/UPG packaging and generated disassembly listings excluded from CAN/BC semantic report, not claimed read. Relevant updater/runtime boundaries retained. No firmware changes. Global unique ledger still pending.

---

---

## 31. V0113 foundations

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/MASTER_REVIEW_V0113_FOUNDATIONS_UK.md)
Source blob: `28efcfeb9578e488a00cb609fb0cd87d6291227a`

## Master review — V0113 foundations, backup and bench gates

2026-12-22. Documentation-only retrospective of 15 source documents. Read against the stock-preserving V0113 strategy and later [integration review](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/MASTER_REVIEW_V0113_INTEGRATION_UK.md). Historical package figures and pending gates are not current firmware build results. No new implementation, hardware test or update image.

### Source-by-source findings

| Source | Retained result and limitation |
|---|---|
| [Development package 1](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_DEVELOPMENT.md) | Exact V0113 application 21788 bytes; relocatable observer bridge at 08002D26 -> 08002CAC, preserves input/registers and stock dispatch, 24-byte wrapper save before C call. Originally unresolved provider/dispatcher. |
| [Context package 2](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_CONTEXT_REPORT.md) | TIM4 pending-clear edge 0800705C -> 08007138; qualified nominal tick (not guaranteed wall time), one shared context, 17-byte BK sample, 200-tick cadence, stock queue priority, transaction commits only after acceptance. |
| [Foreground package 3](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_FOREGROUND_REPORT.md) | Unconditional foreground selector at UPG offset 4FA0; 256-byte UART TX ring descriptor 20000CFC, backing 20001008. Invalid descriptor/loss clears observer. Earlier startup reachability assertion failed; no claim of complete indirect CFG. |
| [Placement package 4](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_PLACEMENT_REPORT.md) | ELF REL section/alignment/branch-range checks and exact reference bytes; first dry run 3320 B Flash/142 B RAM; one candidate RAM raw reference; no ownership inferred. Two memclr dependencies removed, two intentional stock symbols remained. |
| [Handoff](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_HANDOFF_2026-12-20.md) | Historical later package 4 measurement 3368 B Flash/142 B RAM, candidate 08008000 and 20004000. 46 FF pages are not free-space proof. CI model evidence and independent V0112 recovery gate. Historical long-NEXT and PREV/NEXT mapping superseded by owner requirements. |
| [Functional package 9](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_PACKAGE9_FUNCTIONAL.md) | Stock decoded UART RX record excludes SUM, exact six-byte control 07 B0 42 4B 01 OP; START/KEEPALIVE/STOP 1/2/3, trial only. 401 freshness 2000 ticks and CF gate, neutral marker ADC interception; 200/1500/200 tick candidate high/reset/gap. Queue acceptance is not CAN ACK or BC response. Historical active profile 5612 B Flash/232 BSS. |
| [First update object](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_FIRST_UPDATE_OBJECT.md) | ABI 1 caller-owned passive observer, 20-byte input, 120-byte host state/74-byte snapshot; exact nine slot DLCs plus 43E DLC6..8, original record unchanged; 131072 boundary cases, 12 allowed ID/DLC combinations. |
| [First update preparation](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_FIRST_UPDATE_PREPARATION.md) | Integrates independent 433/43E evidence, age handling even with backpressure/negotiation off, half-range wrap safeguards. Original-only UPG compare with conservative protected ranges, not exhaustive authorization. Historical local verification is not a new or approved local workflow. |
| [Observer site](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_OBSERVER_SITE_AUDIT.md) | 15 stock handlers, table 20000574..200005EC; original consumer 32-byte frame and stock dispatch input unchanged. Passive overlap 285/2A0/400/433, 43E independently monitored. Largest uniform in-image run 17 bytes in identity data; no approved insertion range. |
| [Bench readiness](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_BENCH_READINESS.md) | Earlier replacement-core candidate defaults and register readback fault tests; nominal 125 kbit/s CAN, 19200 UART, 1 ms tick remain conditional on actual clocks. Not a stock V0113 deployment proof. |
| [Startup activation](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_STARTUP_ACTIVATION.md) | Candidate source-enable readback before IRQ unmask; mismatch faults and leaves IRQs masked, best-effort disable is not physical isolation. |
| [Shutdown readback](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_SHUTDOWN_READBACK.md) | Candidate source shutdown checks four control fields; 15 failed-disable combinations exercised, fault requires external reset. No electrical safety inference. |
| [Backup validation](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_BACKUP_VALIDATION.md) | Two matching 128 KiB reads, strict pinned V0113 application equality, region hashes and journal diagnostics; cannot establish provenance/restoration alone. |
| [Backup validator re-audit](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_BACKUP_VALIDATOR_REAUDIT.md) | Separate acquisition consistency from exact V0113 equality; different legitimate revision may fail strict reference mode. Recommendation, not implementation. V9 failure log not inspected in source. |
| [Owner V0112 backup](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_OWNER_V0112_BACKUP.md) | Later physical acquisition evidence supersedes earlier “dump absent” statements: two equal complete reads, ZIP CRC and 256 independently reconstructed block CRCs, RDP1 active. Loader identical across V0112/V0113 (10240 bytes); application lengths 21804/21788; original owner archive remains private. No write/restore proof. |

### Reconciled conclusions

- Preserve exact V0113 loader, stock dispatch, LCD/UART and journal; V0112 owner backup is independent recovery reference, not development base. Distinguish archived app-only UPG from full physical readback.
- Identical 15-entry CAN table IDs and 14 callback addresses across revisions, remaining 7FF callback relocated by 4 bytes. Both dispatch sites match at 08002D26; original caller differs (08007724/08007710). Static similarity is not complete semantic equivalence.
- Stock application ends at 08007D2C (V0112) and 08007D1C (V0113), exclusive; stock zero-init ends at 200026A8. Historical RAM/Flash candidates and package metrics must not be mistaken for current approved allocation.
- Preserve the current owner gesture goal: long MODE enters, NEXT advances, long PREV resets, short MODE exits, 10 s idle timeout. Historical package 9 lacked automatic idle exit and ignored short MODE inside INFO; earlier handoff had a different reset key. Do not revive either as final requirements. Physical Raise INFO/BC failure remains unresolved despite earlier trial enqueue tests; these are not proof of success.
- Distinguish observed physical readback, static disassembly, host mocks, ARM build, and actual hardware behavior. No physical restore, timing/stack/queue qualification, or loader acceptance is established by this review.
- Keep recovery source files private; no hardware or firmware changes in this batch. Prior report commit e2ac2daf passed offline regression run 51129066200.

### Audit index (15 source files, exact blob revisions)
- [N12_V0113_CONTEXT_REPORT.md](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_CONTEXT_REPORT.md) — `c29597a7ef59c7dd37cc96dcac6dbf584f6a9c4c`
- [N12_V0113_DEVELOPMENT.md](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_DEVELOPMENT.md) — `82b9bda041f473964137342a68ef9993086cdcb2`
- [N12_V0113_FOREGROUND_REPORT.md](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_FOREGROUND_REPORT.md) — `5269d1291a7a0711a230f2bf469f9293fa09eb99`
- [N12_V0113_HANDOFF_2026-12-20.md](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_HANDOFF_2026-12-20.md) — `ec99f00475d1110658defa8649275e6872bb0b65`
- [N12_V0113_PACKAGE9_FUNCTIONAL.md](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_PACKAGE9_FUNCTIONAL.md) — `ecdb2d7f0178518b1f7a3b4bf9aa0fbe1e4ab363`
- [N12_V0113_PLACEMENT_REPORT.md](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_PLACEMENT_REPORT.md) — `f4d0ba11ab3a626af93004d3bc3012d718bfe165`
- [N12_FIRST_UPDATE_OBJECT.md](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_FIRST_UPDATE_OBJECT.md) — `2c6725038b141fe0925e2697e58872fc40100e36`
- [N12_FIRST_UPDATE_PREPARATION.md](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_FIRST_UPDATE_PREPARATION.md) — `a9a60f35490eb2347a9353521d5cdcb81bbc55aa`
- [N12_OBSERVER_SITE_AUDIT.md](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_OBSERVER_SITE_AUDIT.md) — `b954a7156f5a254fbf54817893fc794864a3133d`
- [N12_STARTUP_ACTIVATION.md](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_STARTUP_ACTIVATION.md) — `86acaf8fb1a44beb5b0c01745ac11e49c5b95368`
- [N12_SHUTDOWN_READBACK.md](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_SHUTDOWN_READBACK.md) — `3faa13f6a088d8260c349e89dd547304cb428524`
- [N12_BENCH_READINESS.md](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_BENCH_READINESS.md) — `804936e5bdfb2ec0a8399ef830e890e6965331e3`
- [N12_BACKUP_VALIDATION.md](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_BACKUP_VALIDATION.md) — `284fc24aa9bbda357b9d8565ed6613276012b94e`
- [N12_BACKUP_VALIDATOR_REAUDIT.md](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_BACKUP_VALIDATOR_REAUDIT.md) — `9121b224b6f1e5232a88392065e870d3cc3ef2e3`
- [N12_OWNER_V0112_BACKUP.md](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_OWNER_V0112_BACKUP.md) — `c71afb75b423f87c09144e82b50558856746e9e5`


---

---

## 32. V0113 integration

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/MASTER_REVIEW_V0113_INTEGRATION_UK.md)
Source blob: `d46d365f6574ab0cca89ae1856f4b6e85d0253ad`


- [Autonomous INFO](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_AUTONOMOUS_INFO.md): independent of HU/UART session; stock call08007636->08004BDC, selector8 record200004A0; single enqueue, non28F unchanged.
- [Bench acceptance](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_BENCH_ACCEPTANCE.md): historical CI50664300552,49 symbols,187 SP instructions, flash4828/6144 BSS228/2048; selected frame sums144/32/48 not worst case. Physical recovery not established in this checkpoint.
- [Final candidate](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_FINAL_CANDIDATE.md): CI50660095497, 12-byte text three spaces Mazda four spaces, ten changed literal bytes, Welcome preserved; six hook allowlist and bootloader equality. Historical nonflashable gate, not current release status.
- [Integration trial](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_INTEGRATION_TRIAL_REPORT.md): CI50630140886, five hooks CAN08002D26 timer0800705C startup08007AC8 foreground08007720 UART08003572; flash3924+16 BSS188, simulation only.
- [Package10](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_PACKAGE10_OPTIMIZATION.md): flash5612->4828 B, BSS228, reserve1316/1820 not stack; ADC4/10 confirmed static; reuse stock07 text writer.
- [Package11](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_PACKAGE11_LCD_CONTRACT.md): FD0F07 +12 ASCII +sum, latest stock text restore, no proven lease on disconnect; no competing UART.
- [Package6](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_PACKAGE6_CHECKPOINT.md): historical B0 dispatcher 07 B0 42 4B 01 action sum, B1 FC10 B1 42 4B 01 slot/fresh seq payload8 sum over bytes1..15; nine slots201/420/265/433/285/400/460/2A0/295, 5Hz max, timeout3000 ticks, passive RX then; later field reports supersede activation status.
- [Package7](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_PACKAGE7_CHECKPOINT.md): six hooks,4064+16 flash,4051 changed bytes, six simulated restored pages, resource-only5180/220; neutral200 ticks, telemetry100 ticks historical candidate.
- [Package8](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_PACKAGE8_CHECKPOINT.md): N32G432CB128KiB/32KiB, C8 24KiB SRAM; candidate20003000..20003800, stock MSP200026A8 gap2392; geometry not ownership. Resource5220/220, selected frames64/144/40/40 not total.
- [UART trial](https://github.com/14vvp93/mt8163_canbus/blob/main/docs/research/recovery/N12_V0113_UART_TRIAL.md): descriptor20000CFC backing20001008 capacity256, enqueue Thumb08005505, empty queue recheck, synchronous foreground only, historical ABI qualification pending.
All ten original documents read. Historical checkpoints not current firmware status; no new tests or firmware modifications. Full review incomplete.

---

---

## 33. PJCAN reference

[Original report](https://github.com/14vvp93/mt8163_canbus/blob/main/research/pjcan/MASTER_REVIEW_UK.md)
Source blob: `782e00da075596ec61771b791a6aec953299ed9d`


- [CAPABILITIES](https://github.com/14vvp93/mt8163_canbus/blob/main/research/pjcan/CAPABILITIES.md): archived 4.0.0.62/63 dispatcher201/265/285/2A0/38A/3BA/400/420/433/460. 401 absent in main dispatcher only. 201 BE RPM<=10000; overlapping B1/B2 /1000 load and B2/B3 /100 speed are suspicious candidates, ROM operations inferred; B6*0.5 throttle. Runtime/revolutions accumulated. 265 bits5/6 enum,285 B0!=0 heuristic. 2A0/3BA shared climate flags, 2A0 reads B4 despite BK DLC4, do not copy. 38A registered object cleanup, no payload decode. 400 overlapping word reads not calibrated. 420 signed int8(B0-40), FF unavailable. 433 B2/B6 magnitudes with B1/B5 bit0, constants unresolved; door B0 bits7..3, B3 bits0/1 sensors. 460 B1 bits5/6 belt candidates. Client scanner API06 337 bytes count+16*21 records IDu32/data8/DLCu8/timestampu64; API07 two-byte control; timestamp units unknown. Client features not vehicle proof.
- [README](https://github.com/14vvp93/mt8163_canbus/blob/main/research/pjcan/README.md): four valid gzip images 4.0.0.6/2.47/0.62/0.63, last two C3 RV32, later0.85/4.1.7.243 protected and not decoded. 0.63 SHA256 5c85d381492b5c342305707983cb7c0738ce9a26d325ff09a6e520102cac14e7. Constructor290/291/28F stride40, initial80000000A0000003. INFO API13/14, bit16->D4.3, clock17->D4.4, change15->D4.7 XOR both edges, clock24 bit21->D7.1 and inverse. Conditional20/A8/20 or A0/28/A0. D7 03/05 conditional. Local mapper no401 gate, full path not proven. Registration10 pointers, period+20 and due+24 initialized zero, 250 timeout,60000 error backoff,10 RX deadline; no fixed wire cadence established. Runs50919970917/50920219658/50920434380 supersede RV64 misdecode. Later Raise PJCAN trial failed physical page change; no repeat without new evidence.
No new binary analysis or firmware changes. Two original docs fully reviewed.
