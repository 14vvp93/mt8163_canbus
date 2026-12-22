# Multi-capture state/source audit and qualified 292 group trial

2026-12-22. [Capture and static audit](https://github.com/14vvp93/mt8163_canbus/actions/runs/51084559575), [offline](https://github.com/14vvp93/mt8163_canbus/actions/runs/51084559655) and [integration](https://github.com/14vvp93/mt8163_canbus/actions/runs/51084559767) passed. Six earlier captures archived losslessly under research/captures/20261222-*.csv.gz. Four device-clock captures span only 0.053–0.202 s and have large cumulative bus error counters; their missing IDs are not evidence of absence.

Three longer SimpleSoft recordings (43.829, 82.694, 32.000 s) contain 71/134/51 copies of 50C=110200, median intervals 619.45/619.68/618.39 ms. All three have the same three 501 payloads (010100,110200,0C0200), near-equal counts; 511 values 010200,110100 and rare 110200. Traffic occurs during idle A0, menu 20 and INFO/CLOCK states. Nearest 50C matches 501=110200 in 251/256 observations; nearest preceding/following timing is not sender identity. Periodicity supports service/status traffic more than direct key events, but sender and meaning unresolved. Raise latest has neither 50C nor changing 501/511. The recovered original 15-entry CAN RX table, archived resolved TX calls and initialized RAM descriptor scan contain none of those three IDs. This does not exclude unresolved indirect writers or other ECUs. No frame injection.

## Confirmed LCD grouping mismatch

Host timestamp medians of next frame following 28F (ms):
| Capture | 290 | 291 | 292 |
|---|---:|---:|---:|
| Raise latest | 1.19 | 2.40 | 58.31 |
| SimpleSoft first | 1.22 | 3.63 | 7.40 |
| SimpleSoft clock | 2.76 | 5.77 | 9.07 |
| SimpleSoft reset | 1.19 | 3.43 | 5.21 |

292 within 20 ms of 28F: Raise 33/159, SimpleSoft first 247/271, clock 381/426, reset 151/163. Host batching affects precise timings; robust group difference across three recordings. The original RAM record at 200004DC is 92 02 00 00 00 00 00 00 08 00 00 00 00 00 00 20 00 00 00 00. 200004F0 is 3F0, not 50C. 295 already matches. The independent subnebula BK implementation emits 28F/290/291, not 50C/501/511; not proof of native trip-page activation.

## Isolated source trial

During an active TripComputer menu only, enqueue the exact stock 292 after accepted 28F and the two text records. Preserve its 8 payload bytes and metadata. Claim its ownership only after successful enqueue; only suppress the exact original record pointer if payload/metadata still qualify. Unknown/changed records and queue failure fall back to stock. Revert to normal stock ownership on mode exit or gate loss. Retain original 200-tick INFO/CLOCK cadence, waveform and steering mapping. Do not synthesize 50C/501/511 or alter 401/400.

Target host regression extends actual wrapper with exact record/pass-through tests, rejection/reacquisition and restored exit behavior; existing clock/INFO tests unchanged. CI pending. No installation export or hardware transmission; physical trip switching is not proven.
