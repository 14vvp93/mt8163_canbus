# INFO physical failure triage

Field: long MODE toggles media suppression, PREV/NEXT do not change trip pages. No proof of physical 28F bit delivery. Actual target has a 400-tick first-enqueue deadline, strict 20-byte template predicate, CF and fresh 401 gate, and asymmetric key policy (short 13, long 12 only). Host target test manually invokes enqueue; it does not establish stock cadence. Audit actual scheduler flags, queue return ABI and template writers before changing firmware. No new UPG or physical writes. Existing 200/1500 tick pulses and reset semantics remain experimental.

## Verified follow-up
CI 50820932048 passed. Stock selector 08007610 increments counter, sends 28F at 8, resets at 10. Caller 080037AC (file 102C) reached from 10-tick flag in foreground; nominal 100 ms recurrence, not guaranteed under coalescing. Queue 08004BDC tail calls 08005484, copies 20 bytes synchronously, returns 0 on insufficient room and 1 after committing write index. Thus neither ABI nor nominal 400-tick deadline alone explains failure. Additional writer file 2FF4 modifies 200004AF; inspect it and initial RAM predicate next. No physical proof of bit delivery. No firmware changes.
