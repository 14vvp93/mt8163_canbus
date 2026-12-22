# Ревізія Android: польові тести, INFO, заміна AutoCAN
31 документ прочитано повністю. Історичні результати, не нові випробування.
## CAN, INFO, state
- [Vehicle state](N12_ANDROID_VEHICLE_STATE.md): nine slots, expiry500/2000ms, duplicate rejection, modulo256 gaps not proven UART loss, full wrap ambiguous.
- [Dashboard](N12_DASHBOARD.md): engine/trip/body/climate, diagnostics separate, calibration asterisk.
- [Decoded APK](N12_DECODED_TEST_APK.md): native INFO 05060080/05060000, nine slots, orientation and physical scaling provisional.
- [Second vehicle test](N12_SECOND_VEHICLE_TEST.md): owner FL433 D0=80, FR40 candidate, hatch08 candidate, rear unverified; ACC201 words8000 unavailable,420 D0 FF unavailable, ON zero valid; nine INFO requests no change.
- [INFO counters](N12_INFO_COUNTERS.md): eight u32 SWD counters, marker1 events MODE/PREV/NEXT, blocked, installed, attempts, accepted, rejected; no bus ACK.
- [Gate trial](N12_INFO_GATE_FIELD_TRIAL.md): remove recurring401 freshness only, retain initial CF and guards; owner no change.
- [Idle return](N12_INFO_IDLE_RETURN.md): 20/A8/A0/20, preserve record byte19; all256 D4 values, MANYA inspired not SS proof.
- [Independent payload](N12_INFO_INDEPENDENT_PAYLOAD.md): full 28F template, 200/1500 ticks, CF retained. 2026-12-21 ON no switch; valid2070 invalid0 gaps611 stale9 rejected0, six INFO pages null. 400=0024FFFE00480112 avg7.2 range274 avg speed36. B1 stock FD vs expected FC explains missing diagnostic path, not BC failure; exact flashed image unverified.
- [TX snapshot](N12_INFO_TX_SNAPSHOT.md): slots13/14 latest accepted low/high28F, not chronological or physical TX.
- [UART diag](N12_INFO_UART_DIAG.md): B1 slots9..12 pairs LE u32, rotate500 ticks, queue headroom, independent sequence; historical actual send test absent.
- [UART field test](N12_INFO_UART_FIELD_TEST.md): 100/200/2000ms blocked before TX by baseline/busy; replace baseline with documented native bodies; no physical proof.
- [Java keys](N12_JAVA_KEYS.md): Java17 core, API28 target,1200 hold/5000 idle/stuck, release-triggered long action, duplicate suppression, cancellation, typed disabled-by-default action router,20008 boundaries; no platform execution.
- [SimpleSoft10501](N12_SIMPLESOFT_10501_UART.md): M3_XP02 OpelGeneral packet2, CLOCK FD0506150020, SET FD0506160021, release FD050600000B, ACC ON FD0504000009 OFF FD050401000A, BE SUM16, 200ms repeat. Owner confirms switch/reset, SET candidate INFO equivalent, threshold unknown, UART not CAN. OwnerAutoCan3fffa8c matches.
## Host protocol and migration
- [Replacement audit](RAISE_AUTOCAN_REPLACEMENT_AUDIT.md): MT8163 ttyS2 direct, primary ring3072/read2048, boot restart, update request/release coordination, mixed type3/old type1 19200. Preserve system keys/media/ACC/reverse/climate, no concurrent reader, DAC/SELinux/native lifecycle unverified.
- [DEX branch](RAISE_FC_DEX_BRANCH_VERIFIED.md): original classes9.dex ParseData unknown FC returns, only12/29/32/40 handled. Supersedes JADX uncertainty, auxiliary decoders still unverified. FYT79/589903 same callback,65827 different38400 protocol, not MT8163 compatibility proof.
- [FC boundary](RAISE_FC_EXTENSION_HOST_BOUNDARY.md): mixed callback ack0 no ACK write; 15360 synthetic FC frames lengths1..60, zero payload fails inferred stock parser. Unknown FC main decoder uncertainty superseded by DEX; aux dispatch remains. DE test only, not allocated.
- [Independent parser](RAISE_INDEPENDENT_UART_PARSER.md): explicit standard/mixed,64-byte bound,28681 assertions, empty payload mathematically accepted not stock parity, corrupted length recovery needs reset policy.
- [MT8163 integration](RAISE_MT8163_INTEGRATION_AUDIT.md): three archived logs1660 chunks35209 bytes817 standard frames all FD090000000000000009, zero mixed, no semantic Raise proof; one SS profile, two logs retrieval failed. MCU service key injection API permission unverified. Outdoor broadcast hcn.air.outdoor_temp extra hcn.air.extra.outdoor_temp.
- [Stock decoder](RAISE_STOCK_HOST_DECODER.md): mixed FC40 four doors+trip, old FD40 six doors no trip; FD21 climate, FD27 raw/2-40 ambient, mixed AMB provisional,29/31 unresolved fixed FD; key12 values12/13 reversed old vs mixed; steering raw LE center7744 not degrees.3119 synthetic assertions, no actual cabin/speed/RPM proof.
## Updater transport: adjacent scope, not BC algorithms
- [Bench service](N12_BENCH_SERVICE.md): foreground,10min wakelock, explicit confirmation, disconnect barrier, no automatic AutoCAN stop/restart.
- [Fault regression](N12_FAULT_REGRESSION.md):11 fake scenarios, corrected mode6 expectation.
- [Final bench audit](N12_FINAL_BENCH_AUDIT.md): three sizes21920/27740/28800, PTY RPC/termios tests, physical UART/root/SELinux/power loss unverified.
- [Firmware panel](N12_FIRMWARE_PANEL.md): SAF UPG/SHA, integrity not authenticity, no UART.
- [Frame parity](N12_FRAME_PARITY.md):800 deterministic vectors vs Python, not physical timing.
- [Native audit](N12_NATIVE_AUDIT.md): partial writes/EAGAIN POLLOUT, tcdrain before baud switch, exclusive ownership, kernel stall unverified.
- [Package guard](N12_PACKAGE_GUARD.md): owner no fixed size allowlist, bounds/alignment/SHA retained.
- [Python parity](N12_PYTHON_PARITY_AUDIT.md): buffered parse before read, progress1s, transfer300s, helper exit/restore checks.
- [Recovery](N12_RECOVERY.md): pending SHA, explicit same-image recovery, clear only success+close,10s RPC watchdog, physical recovery unproven.
- [Session parity](N12_SESSION_PARITY.md): virtual fragmented loader27740 bytes, identical TX/baud normal path only.
- [UART probe](N12_UART_PROBE.md): root/exclusive/termios read-only, no baud change/write.
- [Update guards](N12_UPDATE_GUARDS.md): deadlines30/5/3s, su destruction not proven root cleanup, no auto resume.
## Boundary
Android directory original 51 documents now reviewed in two batches (20+31). No firmware change. Full cross-repository review remains incomplete; other directories and repositories still need inventory reconciliation.
