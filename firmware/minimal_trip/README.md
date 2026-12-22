# Minimal Trip Firmware (MTF)

Independent experimental application for RZ-MZD05 / N32G432CB, not a patch of the Raise application. Preserve the original bootloader and existing recovery images. Primary evidence: [master report](../../docs/CANBUS_MASTER_REPORT_EN.md).

## Scope
Only OEM trip display control on MS-CAN 125 kbit/s. No Android telemetry, UART protocol, climate, doors, branding or unrelated handlers. Do not initialize SPI or unknown GPIO unless evidence establishes necessity. No flashable release until startup, vector/linker layout, update packaging and recovery boundaries are checked.

## Experiment order
1. Audit existing independent N12 startup, clock, CAN pin mapping, transceiver control, linker and packaging. Establish bounded listen-only bring-up.
2. Compare SimpleSoft wake-to-first-successful INFO with Raise captures, including 0x401/0x400 feedback and sender attribution. Do not assume 0x401 is a command or D4 bit7 is DIS enable.
3. Implement one bounded CAN TX owner and evidence-backed minimal display sequence; test offline before vehicle use. Matching four 0x28F payloads, isolated 0x50C and grouped 0x292 already failed in previous trials; isolation of the application is the new variable.
4. Verify on stationary vehicle: baseline LCD, CLOCK positive control, INFO page change, reset only after INFO succeeds. Capture CAN and compare feedback. Stop TX on faults; no unrelated CAN IDs.
5. Add steering input only after verifying its physical source; intended long MODE enter, NEXT advance, long PREV reset, short MODE exit, 10 s timeout. No assumption that UART is required.

## Status
Specification only. No compiled or flashable firmware yet. Physical recovery remains unverified. Work through GitHub Actions; keep prior firmware untouched.

## Autonomous application scope
No runtime head-unit UART, Android application, media forwarding or unrelated telemetry. Preserve stock bootloader for updates only. MODE long enters, short exits; NEXT short advances, long resets; PREV long invokes CLOCK regardless of MODE; MUTE held 2 s cycles eight profiles. LCD label is 12 characters including 0/1 state. Selector 4 ADC bins are reused from N12_ADC_KEY_STATE.md; sample every 10 ms with 50 ms debounce. Physical ADC setup and board integration remain pending. All testing through GitHub Actions.
