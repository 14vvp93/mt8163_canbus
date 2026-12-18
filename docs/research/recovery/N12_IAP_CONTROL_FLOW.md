# N12 stock IAP control-flow and interrupted-update audit

Scope: original 10240-byte IAP-RZ-00-0002-N12, SHA256
`8857c668574ec68f1119850e5e3514eb5727a54f7f114fb7793fa81abf52dd50`.
Source: [pinned original backup at 17233a1](https://github.com/razziedazzel/mazda6-canbox-firmware/tree/17233a1e073b1f7e9e05caedfaeb0fd2ec31d441/stock-backup);
provenance and header comparison in [previous audit](N12_STOCK_IAP_REVERSE.md).
Baseline 9f8dc0f, [CI passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/50253181843).
All addresses below are file offsets relative to 0x08000000 unless identified as absolute.
No device I/O, firmware modification, installation artifact or physical fault injection.

## Dispatch coverage

The state transition function at 1E78..1F8C was independently transcribed
and compared against an interpreter of its actual branch instructions.
The interpreter terminates at action labels, not at physical helpers.
Every event byte was classified for each of the 11 defined states:
2816 cases, 25 active state/event combinations. The table describes
internal events, not UART command bytes or an update procedure.

| State | Event: next state or action |
| --- | --- |
| 0 | 1: state 1; 2: state 2; 3 and 4: state 1 |
| 1 | 5: handshake; 11: state 4 |
| 2 | 5: handshake; 6: state 9; 11: state 3 |
| 3 | 8 and 14: state 7; 9: request; 13: state 5 |
| 4 | 8: error 1 and state 8; 9: request; 13: state 5; 14: state 8 |
| 5 | No handled event in this dispatcher; erase loop advances directly to state 6 |
| 6 | 8: error 1 and state 8; 9: request; 15: state 8; 16: state 10 |
| 7 | 7: state 9 |
| 8 | 7: state 1 |
| 9 | 10: reset |
| 10 | 10: clear marker and attempt handoff |

Other events are ignored by this function. Initial selection at 1B88..1BA0
maps cached marker 0x61 to event 2, marker 6 to event 3, otherwise 4.
RX at 1FA8 dispatches event 11 on selector 81 and event 12 on selector 82;
event 12 is ignored in every defined dispatcher state. This does not exclude
other receive-side effects.

The timer service at 1BA8 uses accumulated ticks rather than measured wall time.
State 1 has a 1000-tick handshake threshold. State 2 also has a 10000-tick
reset-pending threshold. States 3, 4, 6 repeat requests at threshold 1000:
six repeat events before the next expiry emits event 8. State 5 steps
an erase cursor at threshold 10, covering 116 nominal addresses at 1024-byte
increments. The erase helper's return is not checked at this call site.
This is not evidence of physical page geometry or successful erasure.
States 7/8 wait on threshold 10000, and states 9/10 use threshold 1000.
The ISR's boolean event flag can coalesce; actual wall times are not proven.

## Critical finding 1: delayed handoff does not recheck the update marker

- Startup 2240..2272 reads absolute 0x0801F800 through helper 0F94 and
  caches the marker at RAM 0x20000098. Marker 6 or 0x61 skips the immediate
  application handoff; other markers permit the first-word check.
- If execution reaches IAP initialization, 2282..2288 sets the countdown
  at RAM 0x20000009 to 8 independently of the cached marker.
- The foreground branch at 1900 calls countdown handler 06B0. The timer ISR
  sets its flag at 12B8..12CE after 1000 nominal timer updates; eight foreground
  consumptions reach zero. ISR updates can coalesce at the foreground flag.
  Timer prescaler 539 and auto-reload 99 imply 54000 input clock cycles per
  update, not a measured seconds value.
- Header acceptance at 1E60..1E62 clears this countdown during the active
  update; a reboot initializes it again. At 06B0..06F8 the delayed path checks
  whether the first application word is nonblank, but does not recheck
  the cached or flash update marker.
- Both handoff paths use 0D44..0D60, which checks a stack-pointer mask
  and branches using the application's reset vector. It does not validate a
  complete application image, checksum or reset-vector range.

In the inspected control flow, interruption after programming a qualifying
first application word may therefore leave a nonblank partial image eligible
for delayed handoff, even with marker 6 still present. No claim is made
that the physical device would necessarily boot, that the reset vector is
valid, or that recovery after the jump is impossible. This disproves treating
the marker alone as a reliable interrupted-update protection mechanism.

## Critical finding 2: exhausted retries do not necessarily prevent completion

The programming helper 171C..1786 compares written words with readback and
returns zero on failure. Its caller at 1CC4..1CE0 performs up to five
attempts, but the exhausted branch reaches the same received-length and
received-sum checks as a successful attempt. 1CE0..1D24 returns 1 on
unequal received length; equal length and sum lead to return 2, event 16
and completion indication. Both tests operate on received information,
not an independent full-flash checksum. A wrong final sum dispatches
event 15 and error 10.

All 32 possible five-attempt result patterns were evaluated against both
length and sum comparisons (128 cases). All-failed attempts yield two
synthetic combinations reporting continued transfer and one reporting
completion without verified write success. These are conditional control-flow
cases, not independent observed hardware failures or probabilities.
Early successful attempts stop the loop.

Additionally, the destination bound in 20D0 is reached only on the
intermediate return 1, after the programming attempt. Return 2 takes
the 20BC branch directly to the exit at 2074. Hence the 116 KiB comparison
is neither a general pre-write range check nor a final-block guard.

## Version and host differences

The application-version response at 213C..2182 checks the cached marker
against 0x98 (2152). If unequal, the response is "No"; it is not sufficient
evidence that application flash is absent. The equal branch reads version
storage at 0x08004000 with a 31-byte limit. Startup caching and version
semantics are observed in this image only. The previously found request
selector 02 vs Android host expectation 08 has not been reconciled.

## Reproduction and limitations

Run `node tools/reverse/audit_iap_control.mjs <original-loader-file>` against
the exact pinned loader; SHA256 and instruction anchors are required.
The local run matched all dispatcher and retry cases and all selected
startup, countdown and destination-range anchors. CI runs
`test_audit_iap_control.mjs` on synthetic branch operands and semantic
cases; the original third-party binary is not redistributed or required
in CI. The restricted interpreter is not a full MCU emulator; physical
Flash controller behavior and actual timing remain unverified.

Deployment remains unqualified. A success indication and saved update marker
are insufficient recovery evidence. Require actual board identity, installed
IAP hash, non-destructive verified backup, independent recovery and physical
route evidence before any first write. Do not reproduce faults on the
installed adapter. The remaining loader work should focus on the stock
application-to-IAP transition and compatible host/version evidence, without
generating update traffic.
