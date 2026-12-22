# Minimal Trip V005 — functional correction

Supersedes V004 diagnostic; no diagnostic-only vehicle test required. V003 intermittent LCD and unresponsive keys reported in MINIMAL_TRIP_V003.md.

## Confirmed code omission
[Runtime audit](https://github.com/14vvp93/mt8163_canbus/actions/runs/51163158686), job 158013423546: original main 0x08007ABC calls both 0x080062FE and 0x08007764 before enabling interrupts. The original foreground 0x080076A2 calls 0x08007598 to read the window watchdog counter; if below 127, 0x080076AC calls 0x080075B0 with 126. These access 0x40002C00 and are part of the 10-ms event. V003 skipped the second original startup call and the watchdog maintenance. Actual watchdog activation and whether it caused the observed visible/absent cycle are not measured. V005 restores both startup calls and this exact maintenance at 10 ms; no watchdog disable, no modified timeout/window. The hardware initialization now includes the original peripheral setup (including UART/SPI/timer), but the stock foreground and IRQ handlers remain disabled and no stock runtime data forwarded. CAN BTR and clock are checked; only the custom foreground owns the mailbox. The stock initial calibration and startup wait paths remain as originally shipped.

## Functional behavior
- Keep existing eight profiles, profile 0 SimpleSoft, MODE hold enters / short exits, NEXT short sends INFO, long NEXT reset, long PREV CLOCK, MUTE hold cycles profile.
- ADC4 uses bounded read from the verified hardware helpers (not the unbounded conversion/classification); ADC10 is sampled second as in stock. No invented selector-10 trip mapping. Invalid ADC samples clear stale held-key tracking without generating a release action.
- Profile zero/SS FAST/SS SLOW retain neutral 0x20 while showing the label even outside our software menu; this is a deliberate display-refresh hypothesis based on captured SimpleSoft Settings text during 0x20 and blank during 0xA0. No INFO pulse is emitted until the gesture. Other profiles preserve their original neutral policy.
- Retain 212-ms SimpleSoft group and four observed IDs. A failed CAN group no longer exits the menu or credits an unconfirmed selection. Abort an outstanding pulse, retry neutral release. Reset pulse ~2 s, matching prior SimpleSoft capture whose reset feedback occurred around 1.4–1.5 s.
- No new CAN IDs, no change to separate clock segment rendering, no unrelated data path. The physical PREV/NEXT mapping and stock watch-dog reset cause still need actual vehicle confirmation. Bench-only candidate with stock recovery available.

Build through GitHub Actions. V003/V004 source files retained; shared protocol core is updated for V005. V004 is not needed for testing this functional candidate.
