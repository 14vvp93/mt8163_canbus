# Mazda BK CANBOX — authoritative strategy (revision 2)

Approved by owner on 2026-12-07. Supersedes the earlier stock-first / minimal-patch Raise Enhanced strategy. This is the single current architectural decision. Do not switch direction without explicit owner approval.

## Target and objective
Mazda 3 BK 2007 facelift, ZJ-VE 1.4, manual transmission, automatic climate control; existing Raise RZ-MZD05 board, POCKET LINK N12 2504 THF 03007. Host: MT8163 Android 9/API 28, MT8163 Tools. Final objective: independent vehicle-specific application firmware and independent Android CAN service, no dependency on AutoCan.apk. Original Raise is a behavioral reference and recovery baseline, not production application code. Preserve original bootloader if compatible; no bootloader replacement planned. Scope is this vehicle, not a universal decoder.

## Architecture
Vehicle MS-CAN <-> N12 CAN driver <-> validated signal model / display and INFO controller <-> versioned UART transport <-> MT8163 Tools CAN service <-> UI and system integration.
Firmware: small C modules, static allocation, bounded queues, interrupt-facing receive and timer services, foreground processing; no busy-wait or polling loops without bounded purpose. One owner per transmit queue. Default CAN listen-only during bring-up, TX allowlist only for verified display/INFO functions. Unknown GPIO must remain untouched.
Host: one serial owner, independent parser and typed state, event-driven lifecycle, version/capability negotiation, bounded buffering, explicit stale/unknown semantics; XML UI, strings.xml, Android API28, existing Events integration. Do not assume an ordinary APK can open the serial port or inject MCU key events. AutoCan remains temporary reference/rollback until independent service is validated.

## Functional scope and acceptance
| Feature | Current evidence / owner observation | Final requirement |
|---|---|---|
| Doors | Works except trunk | Correct individual door/trunk indication |
| Outside temperature | Missing on Android | Calibrated external temperature on Android; preserve factory behavior |
| Climate | Missing on Android | Setpoint, fan, airflow, A/C, AUTO and other validated flags; factory display preserved |
| Factory LCD | Stock text writers and CAN TX path recovered; physical behavior not fully checked | Existing required information plus custom text and media title; no loss of climate/INFO |
| Steering wheel | Stock handlers exist; verify actual key map | Existing required keys, correct press/release and long holds |
| Trip computer | Stock 0x400 path | Correct average/current consumption, average speed and range where available |
| INFO | Raise MODE navigation does not work as desired | MODE entry, PREV/NEXT navigation, reset and exit; capture actual semantics |
| Speed/RPM/coolant | Public CAN evidence; no confirmed stock instantaneous UART output | Validated real-time values with freshness |
| Clock | Stock 0x85 handler | Preserve required synchronization |
| Text customization | Stock 0x07 ASCII path verified statically | Configurable from MT8163 Tools, provisional 12 visible characters, restore normal text |
| Additional signals | Candidates only | Add only validated, useful signals |

Missing climate and outside temperature refer specifically to Android head unit, not an established factory LCD failure. No cabin temperature requirement. Do not claim physical HVAC actuation support from display-only evidence. No radar/EQ/other model features by default; retain only if required or shown to have a necessary dependency. Feature parity means required target-car behavior, not every original generic capability.

## Development roadmap and gates
A. Baseline and evidence: retain original image/hash and existing research; verify installed model/firmware, active host profile, physical bus and exact hardware. Audit reports before repeating work. Map required functions and dependencies, including CAN display vs local SPI. Record evidence grades.
B. Offline firmware core: verify pending HAL tests; audit register semantics against candidate device packs, design platform boundary, queue ownership and mock MMIO tests. Reuse existing parsers, signal decoding and transport prototypes. Create independent application structure with deterministic scheduler, no production flash image until hardware assumptions are resolved. Build/test host and Cortex-M4 objects; inspect stack/RAM/code size and unresolved symbols.
C. Vehicle protocol: implement validated CAN receive map, typed state and freshness. Diagnose trunk, ambient and climate using input -> firmware -> UART -> Android chain. Implement display text and INFO as isolated state machines, with stock timing/flags preserved where necessary. Verify 0x292, text width, ownership, SPI role, gesture duration and PREV semantics before vehicle TX. No speculative actuator commands.
D. Independent host protocol: define version, message types, framing, checksum, maximum length, sequence, capability negotiation, timeouts/reconnect, unknown/stale representation, priority and bounded bandwidth. Prefer compact/simple implementation. 19200 8N1 is baseline (1920 bytes/s theoretical); change baud only after link validation. New framing/IDs not selected yet. Existing candidate FC protocol is a prototype, not binding.
E. Hardware and recovery gate: identify exact MCU, supply and header pinout, installed version, readable flash/bootloader/persistence and protection state; verified compatible updater or debugger, known-good recovery image and tested recovery on suitable bench/spare hardware. UPG is application only, not full backup. Do not assume flash gaps or RAM are free. No protection unlock, mass erase, guessed wiring or device flashing without explicit approval and demonstrated recovery. Gate blocks deployment, not offline development.
F. Independent application integration: after hardware gate establish startup/vector/linker layout, peripheral init and bounded ISR behavior, with unknown pins inactive. Preserve bootloader/persistence boundaries. Bench validate passive CAN RX, UART, timebase, queue stress and restart. Then verified display/INFO TX on controlled bench, followed by parked vehicle checks; no unvalidated live CAN TX.
G. MT8163 Tools migration: independent service using verified device access and native serial support; handle ACC/boot, permissions/SELinux, clock/media, keys, Android temperature/climate/door UI, updater coordination and service dependencies. Separate implementation authorization for production repository. Disable AutoCan reversibly only after parity, exclusive ownership and rollback demonstrated; removal only after explicit approval.
H. Acceptance: compare against original on target vehicle, verify doors/trunk, ambient, climate, display, INFO/reset, SWC, trip, live telemetry, reconnect, restart, stale data, power transitions and rollback. Record actual test outcomes. No automatic APK builds; manual workflow_dispatch only. Offline research CI may run on changes, without canceling other tests.

## Current boundaries
No firmware has been flashed; no production MT8163 Tools changes or AutoCan removal authorized by this documentation. Exact MCU, loader acceptance, recovery, physical signals and host permissions remain blockers for deployment. Standalone application development is now active; minimal Raise binary patching is not the primary path. Stock-only experiments are optional reference validation, not a competing architecture.

## Continuation
Read [NEXT_CHAT_HANDOFF.md](NEXT_CHAT_HANDOFF.md), [RESEARCH_STATUS.md](RESEARCH_STATUS.md) and [RESEARCH_INDEX.md](RESEARCH_INDEX.md). Each report is historical evidence; architectural recommendations inside old reports are superseded. Work in packages, record commits and verified test results, do not repeat completed work without a new hypothesis. English documentation. 
