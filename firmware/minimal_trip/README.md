# Minimal Trip Firmware (MTF)

Independent experimental application for RZ-MZD05 / N32G432CB, not a patch of the Raise application. Preserve the original bootloader and existing recovery images. Primary evidence: [master report](../../docs/CANBUS_MASTER_REPORT_EN.md).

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

## Original scope (historical)
Only OEM trip display control on MS-CAN 125 kbit/s. No Android telemetry, UART protocol, climate, doors, branding or unrelated handlers. Do not initialize SPI or unknown GPIO unless evidence establishes necessity. No flashable release until startup, vector/linker layout, update packaging and recovery boundaries are checked.

## Experiment order
1. Audit existing independent N12 startup, clock, CAN pin mapping, transceiver control, linker and packaging. Establish bounded listen-only bring-up.
2. Compare SimpleSoft wake-to-first-successful INFO with Raise captures, including 0x401/0x400 feedback and sender attribution. Do not assume 0x401 is a command or D4 bit7 is DIS enable.
3. Implement one bounded CAN TX owner and evidence-backed minimal display sequence; test offline before vehicle use. Matching four 0x28F payloads, isolated 0x50C and grouped 0x292 already failed in previous trials; isolation of the application is the new variable.
4. Verify on stationary vehicle: baseline LCD, CLOCK positive control, INFO page change, reset only after INFO succeeds. Capture CAN and compare feedback. Stop TX on faults; no unrelated CAN IDs.
5. Add steering input only after verifying its physical source; intended long MODE enter, NEXT advance, long NEXT reset, short MODE exit, 10 s timeout. No assumption that UART is required.

## Status
0.1.1 is the accepted field baseline. Use GitHub Actions artifacts only; preserve earlier firmware and recovery images.

## Autonomous application scope
No runtime head-unit UART, Android application, media forwarding or unrelated telemetry. Preserve stock bootloader for updates only. MODE long enters, short exits; NEXT short advances, long resets; PREV long invokes CLOCK regardless of MODE; MUTE held 2 s cycles eight profiles. LCD label is 12 characters including 0/1 state. Selector 4 ADC bins are reused from N12_ADC_KEY_STATE.md; sample every 10 ms with 50 ms debounce. ADC and board integration are implemented; see field baseline above. All testing through GitHub Actions.

## 0.1.2 cleanup candidate
Single SimpleSoft protocol; seven alternate profiles and MUTE profile switching removed. Radio phase counter removed. Hold threshold centralized. Preserve startup, UART diagnostics, IAP and all accepted CAN timings for isolated regression testing. Field validation pending.

## 0.1.3 cleanup candidate
Removed passive RX statistics and !D0–!D5 UART commands; retain FIFO drain, version query, IAP, watchdog, ADC sampling and CAN timing. Fixed obsolete radio_phase reference in host-only replay helper that blocked 0.1.2 CI. Replay tests retained. Field validation pending.

## 0.1.4 DIS startup experiment
0.1.3 confirmed working on vehicle by owner, including independent stock climate display. Remove only experimental DIS startup pair and associated state; retain normal CAN group, radio, timings and safeguards. 0.1.4 field validation pending.

## 0.1.5
Owner confirmed 0.1.4 without DIS startup fails BC switching. Restore exact 0.1.3 DIS startup and omit only 0x292 from normal groups. Keep 0x50C and all pulse timing. Field validation pending.

## 0.1.6
0.1.5 confirmed working on vehicle. Retain DIS and all four CAN IDs. LCD label TripComputer when active, spaces when inactive. No control timing changes.

## 0.1.7
Portable trip core extracted into firmware/trip. Existing runtime uses same source. No CAN timing or payload changes. Field validation pending.

## 0.1.8
MODE hold 1500 ms; NEXT/PREV remain 700 ms. CAN timings unchanged.
