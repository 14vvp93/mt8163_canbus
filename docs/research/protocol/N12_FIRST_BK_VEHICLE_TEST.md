# First successful vehicle BK bridge test

Owner log 2026-12-21 16:36:47–16:39:37: 2219 valid reports, zero invalid, duplicates, stale and rejected frames; sequenceGaps=3. Engine running, vehicle stationary, accelerator pressed around 16:37:08. Owner confirms custom LCD text works; INFO page switching does not.

Observed IDs: 201, 420, 433, 285, 2A0, 295. No positive evidence for 265, 400, 460 in this export. 201 first word changes from 03DE to 0636 during throttle event; second word fluctuates around 4000 while stationary. 420 byte 0 rises 4D to 5A; bytes 2–3 increase and wrap at 00FF. Physical units remain unqualified. Repeated 420 no-data transitions suggest 500 ms freshness is too short; trial 2500 ms, not a measured bus period. Preserve 201 limit and all other slots.

Reverse run 50821334577 confirms initial 28F predicate true, periodic enqueue ABI and additional writer 08005774 modifying byte 15 bit 3 and byte 18 bit 4. Physical INFO failure remains unresolved; do not claim queue acceptance or CAN ACK. No change to INFO behavior until further qualification.

APK log was capped at 32768 characters and grouped lines lacked timestamps. Increase retained text to 262144 characters, keep displayed tail at 32768, timestamp each change line. Still a bounded change log, not a full packet capture.
