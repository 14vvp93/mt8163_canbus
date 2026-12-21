# V0113 INFO foreground owner (experimental)

2026-12-22. Preceding commit 59910668: [offline](https://github.com/14vvp93/mt8163_canbus/actions/runs/50912307044), [integration](https://github.com/14vvp93/mt8163_canbus/actions/runs/50912307112), [public replay](https://github.com/14vvp93/mt8163_canbus/actions/runs/50912307214) all succeeded. The physical switching failure has not been resolved.

## Evidence and decision

- [NRoach BKs2 field notes](https://blog.nroach44.id.au/dis-on-a-mazda3-bks2.html): INFO/SET is D4 bit 3 on 28F; neutral must follow the press. Action occurs at release.
- [MANYA source](https://github.com/porodzinskiy/manya-arduino-sketch/blob/main/manya_v1.ino): 250 ms dedicated redraw, idle D4=20, NEXT one A8 followed by A0, RESET four A8 followed by A0, then idle. See [prior source comparison](N12_BK_INFO_OPEN_IMPLEMENTATIONS.md). No SimpleSoft bus trace or independent MANYA vehicle verification.
- [STM32 sample](https://github.com/chencaidy/mazda_bk_canbox/blob/main/Core/Src/main.c) sends independent press/release with periodic refresh. [PJCAN reverse](../../../research/pjcan/README.md) verifies bit3 and a bit7 toggle but does not establish the exact cadence. Keep these variants separate.
- [Stock queue audit](N12_INFO_FIELD_FAILURE.md) establishes 08004BDC's synchronous 20-byte copy and success=1, with nominal stock 28F cycle 100 ms. [Foreground boundary](../recovery/N12_V0113_FOREGROUND_REPORT.md) places session service in the main loop, after CAN TX/RX and UART RX, not the timer IRQ. The stock scheduler hook at 08007636 is shared with other LCD frames. Its current overlay can only act when that selector actually calls it. Queue acceptance is not CAN ACK.
- [SimpleSoft 10501](../android/N12_SIMPLESOFT_10501_UART.md) confirms same SET key for short and held actions; UART alone cannot establish the vehicle waveform.

Replace the active overlay/timer state with a separate foreground sender, not another bit experiment. The sender uses the same stock CAN queue, validates the exact 28F template and copies it without changing stock RAM. First neutral enqueue must succeed before claiming ownership. While owned, the exact stock 28F scheduler record is consumed without a second queue call. Other records pass through, except the already working TripComputer text overlay. Never add another CAN ID or write the CAN peripheral directly. No dependence on stock periodic selector for custom 28F delivery. Initial stock CF qualification is retained (no recurring 401 requirement); this is still not proof of SimpleSoft behavior. Stock text cadence remains unchanged; not a complete MANYA frame-order reproduction.

## State contract

- On long MODE, first neutral 80 00 00 00 20 00 00 00; 250 tick interval between successful enqueues.
- Short NEXT: one A8; at next interval A0; then one neutral 20 before another press can start.
- Long PREV: four A8 opportunities, each 250 ticks apart; then A0 and 20. One queued extra action; further ones are dropped, not replayed in a burst.
- Exit/10 s timeout: drop queued requests and send release promptly if a high was accepted; only then relinquish ownership. A failed release is retried at 20 tick intervals for up to 500 ticks, after which restore stock. On lost qualification, immediately return to stock; physical neutral delivery cannot be guaranteed under gate or queue failure.
- First-neutral/press starvation cancels custom mode; a partial reset is shortened if late or high elapsed reaches 1250 ticks. Never catch up with a burst. No automatic DIS enable or 401 injection.
- Retain short MODE media, normal PREV/NEXT, stuck-key quarantine, existing CF gate, UART session independence and center text. Counters 5/6/7 now count every high/release attempt/accept/failure; trace low retains last A0, not overwritten by idle. These are queue-level diagnostics only.
- Tests cover tick wrap, every original D4, preservation of byte 19, rejection/retry, queued reset, short press, late/partial cancellation, exit, invalid metadata, independent foreground without mocked scheduler invocation and stock arbitration. Existing host gesture regression and ARM/linked image audit remain required.

This changes experimental firmware only. No actual vehicle transmission, independent restore qualification, UPG export, or flash operation. Timings and receiver response remain to be measured.
