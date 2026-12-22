# Owner Raise capture with ignition ON (2026-12-22)

Owner reports clock setting works, trip-page selection fails, long NEXT rounds/resets time. Ignition ON confirmed, not ACC. [Audit run](https://github.com/14vvp93/mt8163_canbus/actions/runs/51082841133) succeeded; [offline regression](https://github.com/14vvp93/mt8163_canbus/actions/runs/51082841363) passed.

5098 frames, 125 kbps, 29.007412 s, 19 identifiers, no sequence gaps, host timestamps only. SHA256 4f16aeeb92bd8f60e1c381b98127af38b7752ed739f0d20147ae667f3cd79f5b.

- 28F: exactly four previously observed SimpleSoft payloads (A0/00 28, 20/00 89, 28/10 29, 30/08 13). Median 196.6 ms; first menu 2.822 s. Five short INFO frames between 4.824 and 7.226 s get no 401 state transition. Long CLOCK 7.816–9.616 s (10 frames) does change 401 from 0C to 05 at 9.367 s; subsequent INFO/CLOCK changes 05/01. Long INFO 22.821–25.243 s (13 frames), release 25.533. 
- 401: 0C initially, 05/01 during clock adjustments, 00 from 20.267, 08 at 25.537. Feedback bits not assigned physical meanings. 400 constant 0000FFFE270F0110 (290 frames); differs from demonstrated SimpleSoft reset changes. INFO/SET is present; clock rounding is compatible with actual INFO in clock mode.
- 290/291 show Mazda then TripComputer at 2.823 s throughout menu; median 196 ms. 291 ends 00 00 in menu. 292 content matches documented SimpleSoft (0000000020000000), but Raise sends it every ~98 ms rather than ~211 ms in SimpleSoft capture 2. 295 7 zero bytes every ~198 ms.
- Do not switch NEXT/PREV blindly. Compare full known-working SimpleSoft capture including additional ID, LCD control phase, startup state and 401 timeline. Physical action timestamps not separately marked. No firmware changes.

Full raw evidence: research/captures/raise-20261222-latest.csv and simplesoft-20261222-reset.csv; direct comparison workflow pending.

## Direct comparison with working SimpleSoft reset

[Comparison run 51083328905](https://github.com/14vvp93/mt8163_canbus/actions/runs/51083328905) and [offline regression 51083328847](https://github.com/14vvp93/mt8163_canbus/actions/runs/51083328847) passed. SimpleSoft simple3.csv: 5397 frames, SHA256 8d3418f0d3fc929d63fd01c5ebc4039267fac89d2e86d0d4a71657c0d9c68dca. All 19 Raise IDs also occur in SimpleSoft; 50C is SimpleSoft-only.

| ID | Raise | SimpleSoft |
|---|---|---|
| 50C | absent | 11 02 00, 51 frames, median 618.39 ms |
| 501 | 11 02 00 constant | 01 01 00, 11 02 00, 0C 02 00 |
| 511 | 01 02 00 constant | 01 02 00, 11 01 00, 11 02 00 |
| 292 | 00 00 00 00 20 00 00 00; 97.73 ms | identical bytes; 216.00 ms |
| 295 | zero DLC7; 198.18 ms | identical; 199.47 ms |
| 433 | D2 12 or 10 | D2 10 constant |
| 401 | 0C initial; 05/01 clock steps; 00/08 later | 00 initial; first INFO produces 04, long INFO 24 then AC, later 28/2C/64/20 |
| 400 | 0000FFFE270F0110 constant | two data changes on reset |

Common observed values for 023, 201, 265, 285, 420, 460, 4F0, 2A0, 3F0. Timing of 28F/290/291 broadly similar (~196 ms Raise vs ~215 ms SimpleSoft). Short INFO pulses in SimpleSoft also include single high frames and immediate neutral, so simply increasing the high duration is not supported as the first fix. 401 differences are evidence of different receiver state, not decoded semantic bits. 50C, 501 and 511 sender and purpose are not established; do not transmit or override blindly. Investigate state at ACC/ON and the extra ID's source; then isolate a source-qualified grouped 292 cadence trial while retaining clock controls. No installation image or firmware modifications.
