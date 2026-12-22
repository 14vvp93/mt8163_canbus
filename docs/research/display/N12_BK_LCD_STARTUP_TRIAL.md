# LCD startup and Settings sequence — 2026-12-22

Previous compact trial beef1e90: offline regression and public BK replay succeeded; integration #140 failed at the target group count assertion before the active firmware link (not a verified fit). The new assertion demonstrates the pre-entry group, no early 28F, and the next group immediately preceding the neutral 28F.

Owner capture after the 50C experiment: 44 frames at approximately 623 ms median, first 50C just after 401; 501/511 cycle more like SimpleSoft; short INFO still fails to change the observed 401 state. This is not proof that 401 means ACC or that 50C enables native BC.

New bounded experiment:
- First successful eligible neutral stock 28F uses D4=20; after 150 ticks the foreground attempts blank 290/291 only if still containing the patched Hello greeting. Later eligible neutral 28F uses A0. Exact stock text descriptor/address retained, unrelated text forwarded. A failed clearing enqueue falls back to the next stock greeting transmission; no burst retry. Re-arm on gate shutdown; physical ACC correlation and exact greeting-to-display timing remain unverified.
- Already introduced Setting, 400-tick menu pre-entry, and 212-tick menu cadence retained. Test records actual 290/291/292/28F order and startup clear bytes.
- 50C freshness and cadence, 401/400/501/511, Android and key mapping unchanged. No new CAN ID.
- UART trial compiled with -Oz for the fixed 0x1800-byte region; size and stack audit still mandatory. No linker-range expansion.
- Owner requested this specific bench experiment; one-time export remains explicitly marked unqualified. Physical restore and native page change not verified. No deployment claim or hardware operations.

CI pending. The 150-tick delay is a candidate schedule measured from first accepted eligible 28F, not a proven ACC timestamp. 

CI #141: offline #368 and public replay #98 passed; target host regressions passed (including startup and menu ordering), then active link failed at 236 bytes over the fixed 6144-byte region. Enable per-function/data sections and garbage collection for the active link, keeping explicit roots for all six stock hook destinations and all previously required symbols. No source behavior or size boundary changed; rerun all validation.
