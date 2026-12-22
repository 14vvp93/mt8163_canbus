# Ревізія телеметрії та CAN моделей
9 нових повністю прочитаних документів.
- [Source boundary](RAISE_BK_SOURCE_BOUNDARY_REVIEW.md): OEM HS fuel level/distance/injection, MS ambient/RPM/speed/coolant/trip; no numeric IDs in chart. Madox 2006 AU AT, HS4F2 odometer candidate, high beam and binary occupancy; Polish 2007 diesel confirms28F/290/291/400 without radio. Simulator460 D1 A1 vs A0 candidate only, wrong265 DLC. Drive2 inaccessible.
- [Trip crosscheck](RAISE_BK_TRIP_COMPUTER_CROSSCHECK.md): subnebula/Nroach 125kbps, 201 BE RPM/speed100,265 bits5/6,285 bit5,400 four BE words,420 D0 abs(raw-40) flawed, D2 modulo counter conflicting0.1/0.2mL,433 door/handbrake/reverse. 65536 arithmetic tests not calibration. PJCan PDF inaccessible in historical pass.
- [MS crosscheck](RAISE_MS_CAN_TELEMETRY_CROSSCHECK.md): exact15 stock IDs;201/265/295/420/460 absent; OEM confirms signal existence not IDs; no cabin mapping. Prior accept-all candidate.
- [Capability](RAISE_CAPABILITY_MAP.md): 14 functional handlers+7FF BX LR; 3F3->31 confirmed six-byte compare/copy, corrects earlier candidate. 482/48B->41 gated B6/E2. 285 sets latch C4 and ED bit7 if high nibble>=40. UART RX12 entries00/06/07/26/83/84/85/90/97/D9/E0/E2. Earlier ESP recommendation superseded.
- [Strategy](RAISE_ENHANCED_STRATEGY.md): owner-approved revision2 independent N12 application and Android service, original reference/recovery, static bounded C, single TX owner, listen-only bringup, verified TX allowlist, unknown GPIO untouched. No AutoCAN removal until parity/rollback. Historical blockers not current status. No automatic APK builds.
- [ARM probe](RAISE_ARM_TELEMETRY_PROBE.md): 201/420/265 DLC8/8/2,27B state,262252 checks,131072 combinations,210B ARM text, stack16/24/0, no ARM execution, no freshness.
- [433 probe](RAISE_STATUS_PROBE_433.md): 36B state,262275 checks.
- [Extended](RAISE_EXTENDED_PROBE.md): seven IDs201/420/265/433/285/400/460,63B,262356 checks.
- [Host model](RAISE_TELEMETRY_HOST_MODEL.md): synthetic700..702 only,200ms cadence,1000ms freshness, empty queue/stock priority, wrap expiry fix,10183 deterministic checks,300000 randomized assertions historical uncommitted harness, one hour9600 offers/8400 skips,12B assumed wire6.25ms, no actual UART.
## Previously fully read but not yet indexed (13)
- [Body sources](N12_BK_BODY_SOURCES.md): independent433/43E timestamps/disagreement, DLC8/6..8,8192 combinations, no inferred trunk; later removed hot path.
- [Dispatch consolidation](N12_BK_DISPATCH_CONSOLIDATION.md): compact slot+1/shared freshness,18432 passive and18432 stock acceptance cases,15 handlers,7FF no-op.
- [Door arbitration](N12_BK_DOOR_ARBITRATION.md): 433 high nibble last writer,43E D4 bits4/5/2/3->7/6/5/4, D4 bit0 OR D5 bit7->3,D4 bit1->2;433 retains extras,400 bit0 only;32768 combinations.
- [Motion freshness](N12_BK_MOTION_FRESHNESS.md):1086 frames201,344 unique,RPM636..1946,speed zero,65536 BE tests, synthetic1388=50km/h not measured.
- [Mixed replay](N12_BK_MIXED_REPLAY.md):20000 synthetic records, shared model not original binary, no real timing.
- [Public replay](N12_BK_PUBLIC_REPLAY.md):14292 MS frames seven sessions,216 VIN frames zeroed, ordinal ticks.
- [Raw signals](N12_BK_RAW_SIGNALS.md):201 second word15124..19804,420 D1=9E,433 D2=08, counter920 zero/158 one/1 two/1 wrap, no new physical semantics.
- [Recovery observer](N12_BK_RECOVERY_OBSERVER.md): ordered validated records before release, fault clears,201 no UART writes, no new TX.
- [Replay coverage](N12_BK_REPLAY_COVERAGE.md): CI49079521447/49079521493,29088 matching UART bytes public,97634 synthetic, BSS1344/text10114;3535 short401 rejected then corrected.
- [Short401](N12_BK_SHORT_401.md): stock zero-fill beyond DLC, CF latch,ED bit6 from D3 bit1; DLC1..8 accepted, absent D3 clears flag, DLC0 rejected conservatively;524288 combinations.
- [Typed snapshot](N12_BK_TYPED_SNAPSHOT.md): nine sources, per-source freshness, stale zero/mask, lifecycle RUN/no CAN fault/drop,512 masks.
- [Compact probe](RAISE_BK_COMPACT_PROBE.md): nine IDs,58B state, no initial freshness.
- [Integrated probe](RAISE_BK_INTEGRATED_PROBE.md):100B state, nine sources, historical prototype.
## Boundary
22 sources indexed here, 9 newly read and 13 previously read. No firmware changes or new tests. Full cross-repository review incomplete.
