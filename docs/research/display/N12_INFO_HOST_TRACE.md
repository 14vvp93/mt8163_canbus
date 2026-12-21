# INFO host trace package (2026-12-21)

Prior owner test confirmed ignition ON but no short page switch. Long INFO rounded the clock, consistent with native INFO; do not repeat long-hold or MD IN experiments. Current installed Raise V0113 and MT8163 Tools unchanged.

## New evidence from pinned owner AutoCan
[CanService lines 5887–5922](https://github.com/14vvp93/public_worker/blob/3fffa8c04c57ece5e46fdacd65f1ab88a3a540c4/artifacts/OwnerAutoCan/jadx/autocan/service/CanService.java#L5887-L5922): sendData is synchronized, calls PacketManager.pack and mOutputStream.write(packet), returns boolean. Success establishes host stream write only, not the bytes reaching the adapter or CAN ACK. Old app scheduled release before the press call returned, and discarded useful stock LEN04 observations. That timing issue is plausible, not a demonstrated physical cause.

## APK change
- Passive 10-second trace: no transmission; optionally tap existing native INFO on the parked vehicle with ignition ON. Records 06,26,07,85 completion, observed short-body prior-tail candidate, relative times and failures. Body bytes only for control commands; no full text payload. A 64-event cap reports dropped rows.
- Optional existing native short press only (200 ms), releases once after press write returns, with explicit measured delay. No long/reset commands or new CAN values; no auto repeat, no firmware writes. The event count is bounded; the result is exported two seconds after the release attempt so a late release is not omitted. Profile change prevents release to a different decoder. Handler and OS scheduling remain unqualified.
- Capture within existing synchronized send replacement, not a second competing hook. The dedicated authorized client receives a bounded text result via callback transaction 6. Existing callback modes remain isolated. No firmware 28F/401 telemetry is invented. A successful write or prior-tail candidate is not proof of actual physical UART/CAN delivery.
- On BK session loss DATA resets, rather than continuing to show stale CAN values. Decoder formulas unchanged.

## Field evidence needed
1. Park, ignition ON, CONNECT; in DIAGNOSTICS select INFO TEST > passive trace if native INFO exists. If absent and a single short test is needed, choose 200 ms + trace. Keep audio stable; no long press. Record LCD page before/after with MARK and export log. The 285 and 400 raw snapshots aid correlation, not proof of display state.
2. If host write/release timing and competing 06/26 are clean but LCD unchanged, passive capture of actual MS-CAN 28F/401 plus 285,400 and LCD display is required. Compare Raise and working SimpleSoft with equal ignition/display state; do not change Raise firmware or invent 401. Existing 9-ID bridge cannot observe 28F/401. Do not infer page from CAN400.
3. CI compiles pure trace regression and standalone APK. On-car verification pending.
