# Vehicle state and offline INFO gestures

Sources reopened: firmware/raise_stock_host_decoder.mjs, firmware/raise_uart_host_parser.mjs, RAISE_INFO_MODE_CONTROL.md, RAISE_INFO_CAN_RESET.md and RAISE_INFO_MODE_SOURCES.md. User-observed SimpleSoft behavior motivates the gesture policy, not a claim of Raise vehicle support.

## State model

firmware/raise_vehicle_state_model.mjs keeps independent snapshots of doors, climate, ambient, trip and steering. Unreceived groups are null; received groups expose value and ageMs. Values are copied on input/output. Reset clears all groups. No automatic expiration or universal freshness threshold chosen; consumers must interpret age and provisional fields. No speed/RPM/cabin-temperature invention.

## Gesture model

Uses caller-supplied monotonic milliseconds. Proposed test defaults: hold 1200 ms, inactivity 10000 ms, stuck key 5000 ms. These are design choices, not measured SimpleSoft intervals. Long/short actions classified on release rather than sending commands during a hold. Repeated press of same raw key does not restart hold. MODE long toggles INFO, NEXT/PREV short produce requests while in INFO, NEXT long produces reset request. PREV long ignored in INFO. Other known keys generate normal abstract intents; no Android input injection or repeat scheduling. Timeout expires INFO when no key is down; missing release cancels at stuck threshold. Conflicting key press cancels previous gesture; stuck cancellation suppresses subsequent presses until explicit release. Reset clears gesture state. No actual timers or device lifecycle integration implemented.

## Executed tests

Initial commit a5fd35f: 1036 assertions passed against real committed parser and semantic decoder using synthetic UART fixtures. Added six regression assertions and suppression of stuck-key repeats until release, commit bb3da0c: 1042 assertions passed. Both profiles exercised for reversed PREV/NEXT mappings, state isolation, age/copy semantics, short/long boundary, duplicate press/release, INFO entry/exit, reset intent, idle expiry, missing release and replacement key. 1000 hold-duration assertions around threshold. 

## Limits

INFO intents are strings only. Native PREV and duration-dependent reset not established. No guessed CAN payloads, no CAN or UART transmission, no Android key injection. State age is not a proof of freshness; future lifecycle policy and actual capture needed. On-device stock volume repeat and immediate press behavior are not reproduced by release-only test model. No firmware, AutoCAN, or MT8163 Tools changes. Next: validate lifecycle and real packet sources before connecting any intents to hardware.