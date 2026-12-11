# Exhaustive public Mazda3 BK capture audit

Original source: https://she-devel.com/Mazda3_raw_CAN_monitor.txt
Vehicle described by author: 2005 first-generation manual-transmission hatchback, not target 2007 EU ZJ-VE. https://she-devel.com/Mazda3_Controller_Area_Network_Experimentation.html
Local direct retrieval failed DNS; GitHub Actions curl succeeded twice, runs 47582930640 (job 145871312090) and 47583105862 (job 145871864227). Both downloaded identical 1076123-byte file SHA256 3a6f10964c2c6b4917e55f68ebae2179921946ea6669605f7d960b635ddee448. Reproducible workflow .github/workflows/raise-bk-public-log-audit.yml, second revision commit 042cf95ebbd3479a320a0f539b84c80b1a1c2e96. No APK build or vehicle operations.

## Accounting

Python splitlines yielded 43438 lines (web indexed view reports 43427; line normalization differs). 43311 valid standard-ID records with matching DLC, 85 nonblank nonframe lines, 42 blank; sum 43438. HS 29019 frames, MS 14292. Second run parses experiment markers and separate STMA monitor sessions; first run mistakenly inherited protocol-description text as section labels. Second run recognizes two spurious command labels (ADTPDP/ASTP31); these are not experimental labels. First two MS sessions should be regarded as unlabeled. All counts unchanged between runs. No time stamps or packet loss accounting available, so no true message rate or completeness of vehicle traffic claim.

## All MS IDs in this file

| ID | DLC | Count | Unique payloads |
|---|---:|---:|---:|
| 023 |1|544|1|
| 201 |8|1086|344|
| 265 |2|2186|2|
| 285 |3|1087|1|
| 400 |8|1085|1|
| 401 |1|3535|1|
| 420 |8|1086|170|
| 433 |8|1084|2|
| 460 |8|1087|1|
| 4F3 |8|108|1|
| 4F4 |8|108|1|
| 4FA |3|108|1|
| 501 |3|593|1|
| 511 |3|595|1|

Only 201,265,420,433 vary. 285,400,401,433 are the only IDs in both this MS census and recovered Raise CAN dispatcher; absence of other IDs in this capture does not establish nonexistence on other vehicles/configurations. 430 appears exclusively in HS (334 frames,16 unique). Do not use 430 as MS fuel-level signal. Full HS census 190,200,201,205,20F,211,212,228,231,240,420,430,433,4B0,4EA,4F0,4F1,4F3,4F4.

## Exact session tests

MS sessions in order: unlabeled 4441, unlabeled 1453, blinker 1331, headlights 1665, #accelerator 748, door 3469, accelerator 1185 frames. First 201 BE word range 636..1946 (233 distinct); second BE word 15124..19804 (117 distinct); speed word always zero; b6 0..57 (38 distinct). This corroborates stationary capture and dynamic engine data, not moving-speed calibration or exact torque units. No timestamped instrument reference.

265 only b0 mask 20 varies. In blinker session 215 frames, 20 transitions; two further transitions in first unlabeled session. No other session transitions. Supports left lamp phase with prior source, not right/hazard behavior in this sample. 433 only b0 mask 80 varies. In door session 263 frames,20 transitions; 18 further transitions in first unlabeled session. No other bits change. Headlights-labelled session did not produce changes in 433, so no mapping validated for lighting here. 433 b2 always 08, b5 always 0C, b6 always F0. Both cabin and ambient calibration unresolved from this dataset.

420 b0 range 136..141 (candidate 96..101 C with minus40), b1 constant 9E, b2 varies with 155 distinct values, b3..7 all zero. Within each of seven continuous monitor sessions (excluding gaps), 1079 adjacent b2 differences modulo256: 920 zero,158 one,1 two, no others. One observed wrap across adjacent frames. Strong evidence of an 8-bit cyclic counter, no calibrated unit, cannot infer total fuel across monitor gaps or distinguish lost frames. Prior BK source conflicting fuel units remain unresolved. 400 always 01 22 FF FE 00 79 FF FE. FFFE candidate unavailable sentinel, not a physical 65534. Unknown IDs 023,4FA,501,511 constant in this file; no semantic attribution. 460 also constant.

## Broader first-generation source cross-check

- Indexed Madox MS table https://www.madox.net/blog/projects/mazda-can-bus/ (direct web open fails; search index provides full MS section). Adds candidate 433 b3 mask40 high-beam and b4 lights/wiper, 433 b2 temperature speculation, 420 b4 masks02/40 unknown, 501/511 key speculation. Author also speculates 420 warning lamps in comments, no exact mapping validated. Do not relabel unknown fields as confirmed. Madox 400 average-consumption and range byte positions conflict with recovered Raise and BK open-source project; keep explicit evidence source per field.
- https://support.starline.ru/communities/10/topics/127122-mazda-3-2006 explicitly 2006 125kbps, lists 295 A/C clutch and 2A0 climate in addition to 201/265/285/420/433/460/4F3/4F4. 295/2A0 absent from this particular 2005 file. 460 described as seatbelt, Madox speculates key position; cannot resolve from constant data.
- https://github.com/iDoka/awesome-automotive-can-id Mazda section leads to Madox and BL sheets. Its remaining Mazda3 KCD repository https://github.com/silverchris/Mazda3_Canbus_Messages lists skyactive KCD and infotainment files, not established BK MS-CAN map. Do not substitute SkyActiv/BL datasets for BK.
- https://www.mazdaspeedguide.com/i/manuals/mazda3/mazda3/b3e094055430t04 first-gen OEM logical MS chart is useful for signal existence but not numeric IDs.

No comprehensive exact-target 2007 ZJ MS-CAN database recovered. No source establishes exact BK EATC cabin PID. Next prioritize additional existing BK captures with varying states, especially fuel level, climate and motion; no custom scanner per user decision. No firmware modification or CAN transmission.
