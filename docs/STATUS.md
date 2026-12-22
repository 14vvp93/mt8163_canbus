# Current status

Baseline: source commit `8794b5ec1453aa452e69715e7d7fa41903d7782c`; source HAL #57 and Index #137 succeeded. Migration commit `1fd6280b21e356bd922c4223be821c4efe03dcb5` published after [successful import #2](https://github.com/14vvp93/mt8163_canbus/actions/runs/48806013077). All migrated offline regressions passed. Standalone CI is configured; check its run for the current HEAD.

| Area | State |
| --- | --- |
| CAN RX, UART transport, queues, diagnostics | Offline C model and host reference tested; physical device unverified |
| Telemetry | Candidate IDs 201/420/265/433/285/400/460/2A0/295/43E; DLC/units require captures |
| LCD | Unified offline composition and input freshness; unified CAN/SPI event service with ordered input and loss reset; bounded mock transfer |
| Temperature | Stock raw 1570 renderer and 2A0 setpoint arithmetic; explicit qualified CAN overlay with bounded positive AMB policy; signed candidate decoder and opt-in minus/zero rendering; physical layout and scale unresolved |
| Steering buttons | CAN 470 voice/telephone raw codes; isolated stock 47B4 MODE-to-INFO routing recovered; configurable host long-press actions; active caller and MODE/PREV/NEXT CAN source remain unknown |
| UPG | Original payload byte-identical to pinned third-party application; IAP header and 56 required identity comparisons resolved; original control-flow audit identifies delayed handoff despite update marker and completion after exhausted write retries; physical acceptance unverified |
| Hardware | Actual N32G432 V0112 backup verified against two read passes and session log; loader byte-identical to reference IAP-RZ-00-0002-N12. Restore and reporting route unresolved |
| Android | Java 17 key/action core and JS protocol reference; no serial service, platform executor or APK |

Corrected migrated control regression: bit 5 -> 28F data[4] bit 4 and data[7] bit 2; bit 6 -> data[4] bit 3 and data[7] bit 4. The previous migration note and its matching test oracle were wrong. LSLS #26/#25 independently establish source bits 5/6. Original disassembly file offsets 2E60/2FF4. INFO shares data[4] bit 3; gate policy must be validated.

Known limitations: SPI nominal cadence recovered (50 ms event; actual timing unmeasured), CAN nominal cadence recovered (10 ms event, 100 ms cycle; physical timing unmeasured), templates must be fresh and qualified; partial telemetry DLC assumptions; SWC timeout implemented in host policy; physical release timing unverified; INFO gate preserves base state; no physical tests. Do not treat self-consistent tests as independent stock evidence.

Digit placement batch: [source mapping and test boundary](research/display/N12_DIGIT_MODEL.md). No automatic digit overlay in LCD snapshot, pending identification of each digit's purpose. Check the CI result for this revision.

Temperature renderer batch: [1570 instruction evidence](research/display/N12_TEMPERATURE_RENDERER.md). It is an isolated raw-byte helper, not automatically connected to CAN or LCD snapshot. CI must be checked for this revision.

Climate source batch: [2A0 setpoint arithmetic and CAN overlay](research/display/N12_CLIMATE_SOURCE.md). Offline regression #3 passed before this batch. New overlay is explicit; no automatic CAN transmission, no stale source fallback.

HVAC flags batch: [1390 display update and 2A0 A[1] transitions](research/display/N12_HVAC_INDICATORS.md). Offline regression #4 passed before this batch. Physical pictogram names, A[1] initial state and sources of retained bits remain unresolved; status and temperature overlays remain explicit.

LCD composition batch: [input qualification and freshness](research/display/N12_LCD_COMPOSITION.md). Offline regression #5 passed before this batch. Explicit caller qualification and A[1] seed required; physical transmission remains disabled.

SPI batch: [packet and bounded transport model](research/display/N12_SPI_MODEL.md). Offline regression #6 passed before this batch. No physical GPIO adapter or scheduler cadence is assumed.

CI #7 [failed](https://github.com/14vvp93/mt8163_canbus/actions/runs/48814308502) at test_n12_spi.c:69, after all preceding C tests passed. The mock injected TX timeout during the preceding RX phase when writes matched the next byte index. Restrict TX timeout injection to the pre-write phase and print scenario details on mismatch. Driver and assertion expectations unchanged. Full regression required again before further development.

Offline regression #8 [passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/48814795407), resolving #7. [SPI selector and phase trace](research/display/N12_SPI_TRACE.md) now includes auxiliary command 49, invocation counter and exact logical GPIO helper calls. Auxiliary RAM semantics, real pin levels and delay units remain unknown. Verify current CI.

CI #9 [failed](https://github.com/14vvp93/mt8163_canbus/actions/runs/48817142902) on signed/unsigned comparison in SPI trace test; fixed by 63483e7, [CI #10 passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/48818779763). [SPI cadence and initial auxiliary bytes](research/display/N12_SPI_CADENCE.md) records recovered 50-tick call, mode gate, initialized RAM and clock calculation. Runtime auxiliary producers remain unresolved. This batch also fixes the migrated 28F control bit reversal and adds one-hot assertions. Verify new CI before proceeding.

CI #11 [passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/48840430035). [Stock key routing audit](research/display/N12_STOCK_KEY_ROUTE.md) describes newly verified 47B4 and 437C, 401/433 gate dependence, and the limits of the caller scan. Separate C model and regressions; not wired to output. Verify new CI.

CI #12 [passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/48843155382). [Configurable gestures and lifecycle](research/display/N12_CONFIGURABLE_KEYS.md): optional action IDs for media PREV/NEXT and INFO PREV, release-confirmed custom actions, stuck timeout, replacement/cancel/gate loss handling. Android execution and settings UI not implemented. Check new CI.

CI #13 [passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/48843959417). [Java key/action core](research/android/N12_JAVA_KEYS.md) adds the first portable Android-facing classes and JVM regression; no Android framework calls. Verify current CI.

CI #14 [failed](https://github.com/14vvp93/mt8163_canbus/actions/runs/48845146666) after all C/JS tests succeeded, before Java test execution: runner javac emits obsolete source/target 8 option warnings and -Werror rejects them. Keep --release 8 and -Werror; disable only the compiler-options lint category (-Xlint:all,-options). Java source, runtime assertions and all previous tests unchanged. Full regression required before next package.

CI #15 [passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/48845490386), resolving #14. User decision: Java 17 is the Android host language and JDK baseline; API 28 remains the Android minimum. CI pins Temurin 17, restores all lint categories and includes android/** in push triggers. No Android APK or production modifications. Verify current CI.

CI #16 [passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/48845844185). User priority: adapter firmware/recovery only; pause new Android development. [LCD foreground service](research/display/N12_LCD_SERVICE.md) records 10-tick CAN schedule, 50-tick SPI schedule, ordered RX and loss handling; candidate outputs only. Full CI required before next batch.

CI #17 [passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/48846552623). [Signed AMB audit](research/display/N12_AMBIENT_SIGNED.md) confirms stock UXTB/sentinel collision, locates logical middle segments and adds separate opt-in signed renderer. The default positive-only overlay remains unchanged; negative integer layout, decimal annunciators and physical LCD destination require validation. Verify current CI.

CI #18 [passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/48847489248). User requested systematic whole-image reverse before further speculative implementation. [Full reverse work plan](research/recovery/N12_FULL_REVERSE_PLAN.md) and generated [inventory](research/recovery/N12_IMAGE_INVENTORY.json) establish the initial global map from SHA256-verified original. This is a conservative pattern walk, not verified complete disassembly. A1 initialized value confirmed zero; runtime seed qualification still required. Check current CI.

CI #19 [passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/48849804470). Reviewed reset literal branches, scatter callback edges and UART TBB switch; inventory expanded to 19120 walked bytes. Remaining unresolved indirects and semantic boundaries still need review. Verify new CI.

CI #20 [passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/48850998939). [Indirect key route and display audit](research/recovery/N12_INDIRECT_KEY_DISPLAY.md): 39 initialized callback pointers to 47B4 recovered from eight 12-byte-record tables; selector 5 contains MODE/PREV/NEXT/volume/mute codes. Analog processing caller recovered; exact ADC channel/thresholds and selector source remain unverified. CAN and UART indirect dispatch accounted for; timer callback still candidate. Display direct callers narrowed, signed stock LCD path unresolved. Evidence only; check current CI.

[ADC classification and steering state machine](research/recovery/N12_ADC_KEY_STATE.md): corrected prior shifted table numbering, nine tables/43 callback pointers; active normal-mode selectors 4 and 10; midpoint classifier and four-phase marker state machine independently disassembled. Physical wiring, timing, final numeric LCD trace pending. CI #21 passed before this batch.

CI #22 [passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/48854669166). [Numeric display source closure](research/display/N12_NUMERIC_SOURCE_CLOSURE.md) maps all five numeric page inputs to UART85/CAN400, separates them from direct AMB renderer. Physical quantities/units and CAN LCD writers still need review. Evidence only.

CI #23 [passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/48856197410). [Stock CAN LCD templates](research/display/N12_CAN_LCD_TEMPLATES.md) recovered exact initialized records and audited direct literal writers. TX metadata differs from RX; derived-pointer writes and physical routing remain open. No application changes.

CI #24 [passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/48858145076). User requested a single substantial automated research run. New full-reverse workflow uses SHA-gated archival dump records, Capstone ARM Thumb decoding, per-entry conservative constant propagation, watched RAM references, callback table extraction, listing and machine-readable reports. No result claimed until workflow succeeds. Fixture is unchanged encoded original archival records, not an installation output. Check both workflows.

Offline regression #25 passed. Full analysis #1 failed on mistaken expected ADC callback count 43. Independently enumerated all nine RAM tables from archived dump: counts 4,4,4,7,4,4,4,4,4 = 39. Corrected exact per-table and total assertions; no check skipped. New workflow run pending.

Full analysis #2 and offline #26 passed. [Run 2 evidence](research/recovery/N12_FULL_ANALYSIS_RUN2.md) and machine-readable resolved references saved. 7789 decoded candidates, 440 calls, 829 unknown memory contexts. Expanded next-pass reporting for RAM/MMIO and pointer arguments; known misses explicitly retained. No runtime changes.

Full analysis #3 and regression #27 passed. [Run 3](research/recovery/N12_FULL_ANALYSIS_RUN3.md): expanded RAM/MMIO references; UART83 settings transmit IDs 489/480/49A; next pass bounded call argument propagation. No runtime changes. Check both new workflows.

Full analysis #4 and regression #28 passed. [Run 4](research/recovery/N12_FULL_ANALYSIS_RUN4.md): 508 contexts, 1356 RAM, 427 peripheral, 492 unknown-only; SPI aux read resolved; timer callback single-slot iteration confirmed by Capstone. Next bitwise propagation and targeted listings; check both workflows.

Full analysis #5 and regression #29 passed. [Run 5](research/recovery/N12_FULL_ANALYSIS_RUN5.md): ADC phase listing reviewed, bitwise pass no improvement in resolved addresses. New synthetic stack analysis and byte-overlap checks; check both workflows. No runtime changes.

Full analysis #6 and regression #30 passed. Stack analysis classified 192 sites, 300 unknown-only remain. User confirmed reverse-first strategy. New combined CAN/UART audit exports 27 local CFG listings, call closure and RAM references; pending CI. No runtime changes.

Full analysis #7 and regression #31 passed. [Protocol semantic review](research/recovery/N12_PROTOCOL_SEMANTICS_RUN7.md): CAN445 UART32/33 six-byte records, CAN482/48B exact field mapping, CAN43E and UART85/other handlers reviewed. Original listings retained. Reverse-first; no runtime changes. Check current regression.

Regression #32 passed. Added [TX audit package](research/recovery/N12_TX_AUDIT_PACKAGE.md) with UART/CAN call and tail-site reports, literal provenance and scheduler/parser excerpts. Check both workflows. No runtime changes.

Full #8 failed on missing 4804 UART call; regression #33 passed. Corrected direct branch destination recovery for additional callback seeds, retained original assertion and added 4816/47C2 RAM checks. Pending both workflows. No runtime changes.

Full #9 and regression #34 passed. Archived 39 TX sites and reviewed UART modes. Hardware inventory/vector package added, pending CI. No runtime changes.

Full #10 and regression #35 passed. [Persistent storage journal](research/recovery/N12_STORAGE_JOURNAL.md): 64 slots, 64-byte stride, 52 programmed bytes, additive sum; service address 0801F800 overlaps journal. Added storage evidence audit, pending CI. No hardware operations.

Full #11 and regression #36 passed. Consolidated residual audit added: per-entry graph, candidate byte coverage, indirect transfers, unknown memory, IT blocks, remaining subsystem listings. Pending CI. Loader remains absent.

Full #12 and regression #37 passed. 93.01% candidate byte coverage; archived residual evidence and RX/ADC semantic review. Added literal gap and RAM indirect route cross-checks, pending CI. No runtime changes.

Full #13 and regression #38 passed. 1208 of1448 gap bytes literal-referenced; 240 remain. RAM dispatch cross-check passed. Serial service retry logic documented; residual span and serial caller audit pending CI.

Full #14 and regression #39 passed. Reviewed final 240 gap bytes (190 zero-fill candidates,16 self-loops,34 coherent instructions). Archived exact residual spans, serial IRQ and timing evidence. Byte classification is not semantic closure. Next focus semantic parity and bounded tests; no runtime changes.

Offline #40 passed. Added isolated bounded stock UART TX framing model and explicit complete-frame validator, six golden frames and 62464 combination cases, ARM compile. Native COBS path unchanged. Pending regression; no device TX.

Offline #41 passed. Implemented isolated stock CAN445/3F3/482/48B byte transforms, 393216 field cases and golden records, ARM compile. Presence flags and scheduler not integrated. Pending regression; no device TX.

Offline #42 passed. Added logical stock state observer for 13 CAN IDs including shared 2000044E record, status gates and raw trip/ambient fields; 086/2A0 and scheduling remain separate. Pending CI, no device TX.

Offline #43 passed. Added 086 and 2A0 logical transforms; all 15 stock CAN IDs represented. New regression pending. Physical units, cold state and scheduler integration remain open.

Offline #44 passed. Added pre-startup state seed and event-driven stock service candidate, ordered bounded UART messages and CAN3F0 request flag. Pending CI; timing/gate parity and LCD integration remain open. No device TX.

Offline #45 failed compiling test_n12_stock_service.c: three calls omitted the N12StockBatch output argument. Fixed all three call sites; no assertions removed, runtime unchanged. Require successful regression before next integration.

Offline #46 job succeeded, resolving #45. Added qualified foreground adapter model integrating CAN/UART and LCD plus explicit ADC callback routing. No hardware transmission; gate freshness and ADC acquisition remain open. Pending regression.

Offline #47 passed. Added [ADC classifier and four-phase callback model](research/recovery/N12_ADC_KEYS_MODEL.md) for active selectors 4 and 10; exhaustive 8192 sample classifications, exact tick transitions, repeat/release and route tests plus ARM compile configured. Scanner remains isolated pending dual-channel callback/gate audit and acquisition qualification. New regression pending; no hardware TX.

Offline #52 and #53 passed. [Mazda BK SWC source audit](research/recovery/N12_MAZDA_SWC_SOURCE.md): all 15 initialized CAN RX handlers reviewed; only 470 directly emits UART12 (00/30/31/08). Independent BK service resistance ranges all fit selector4 bins under ideal 1 kOhm pull-up assumption; physical adapter wiring not yet confirmed. Next trace ADC pin setup, diagnostic payload and archived capture coverage. Evidence only, no runtime changes.

[ADC hardware and service telemetry audit](research/recovery/N12_ADC_PIN_DIAGNOSTICS.md): fresh archived-byte disassembly confirms PA3/PB1 GPIO startup, ADC4/10 normal rank1 sample selector5 vs diagnostic7, and UART9A two independent big-endian sample fields. N32G435 LQFP48 candidate pins13/19, exact chip and harness continuity remain unverified. Service activation is not passive; do not invoke it on vehicle. Next resolve shared 47B4/437C callback behavior and external pin continuity. Evidence only.

[CAN/ADC key convergence and timer](research/recovery/N12_KEY_MUX_TIMER.md): independent CAN history; shared ADC current/previous pair; timer initial zero, reload20, initial arming unresolved. Isolated model and tests added, existing adapter policy unchanged. Pending regression; no device TX. Next inspect derived timer writers and select explicit collision policy before integration.

Offline #62/#63 passed. [Proposed source-aware key policy](research/recovery/N12_KEY_SOURCE_POLICY.md): explicit input enable mask, duplicate level merging, retained active key, ordered handoff and independent MODE INFO cancellation. Isolated only; 2304 overlap scenarios added. Full-analysis watch ranges expose timer/key RAM accesses; original timer initial arming still unconfirmed. Await actual CI results before further integration.

Full #16 and offline #69/#70 passed. [Qualified key composition](research/recovery/N12_QUALIFIED_KEYS.md): six resolved timer references, no initial arming site; stop speculative timer work. Optional integrated source mask, ADC classifier, CAN level arbitration, loss and additive INFO contribution, legacy model unchanged. New CI pending. Next validate host level contract and return to bounded transport/runtime and recovery gates.

Offline #75/#76 passed. [Bounded stock UART transport](research/recovery/N12_STOCK_TRANSPORT.md): FD parser 1..60 payload, UART error/overflow discontinuity reset, atomic up-to-seven-message batch enqueue. 15360 valid frame scenarios plus malformed/gap/queue tests; CI pending. No command dispatch or physical TX. Next foreground delivery ownership, CAN overflow invalidation and recovery/startup qualification.

Offline #82/#83 passed. [Foreground recovery](research/recovery/N12_FOREGROUND_RECOVERY.md): one retained UART batch, bounded backpressure, fail-closed CAN loss/stale/order invalidation, independent RX gaps, explicit rearm and neutral key resync. No physical delivery guarantee; new CI pending. Next hardware FIFO status and qualified startup/stop/restart with injected mocks, then loader/recovery gates.

Offline baseline 0818605 passed both runs. [Candidate FIFO loss and UART completion](research/recovery/N12_FIFO_UART_COMPLETION.md): observed FIFO overrun episodes now feed existing recovery counter; independent TX ring + TC helper and mock tests. New CI pending; lifecycle and actual silicon qualification remain open.

Offline #90 passed. [Qualified lifecycle candidate](research/recovery/N12_LIFECYCLE.md) adds startup/sync/run/fault/drain/stop composition, explicit reset boundary and ten mock restart cycles. Pending CI; no physical deployment.

Offline #91 passed. [Lifecycle event gates and drain diagnostics](research/recovery/N12_LIFECYCLE_EVENTS.md): guarded CAN/ADC/LCD/UART paths, immediate fault propagation, diagnostic drain timeout and expanded restart tests. New CI pending.

Offline #92 passed. [Bounded foreground scheduler](research/recovery/N12_FOREGROUND_SCHEDULER.md): bounded CAN/UART work, coalesced LCD events, combined loss preflight, caller-qualified ADC and stock flags. New CI pending; physical workload and recovery gates unresolved.

Offline #93 passed. [Recovery decision matrix](research/recovery/N12_RECOVERY_DECISION.md) consolidates four conditional MCU candidates, exact application/journal boundaries, and independent recovery routes. No new hardware identification or deployable firmware. Next offline backup validation; physical access remains blocking.

Offline #94 passed. [Read-only full backup validation](research/recovery/N12_BACKUP_VALIDATION.md) adds exact reference and repeated-read comparison, region hashes and structural journal inspection. Synthetic tests only; CI pending. Real backup and recovery remain unverified.

Offline #95 passed. [IAP application boundary](research/recovery/N12_IAP_BOUNDARY.md) independently rechecks marker/vector literals, reset callers and startup comparison; SHA-gated evidence regression added. Loader absent; CI pending.

Offline #96 passed. [Original UPG metadata regression](research/recovery/N12_UPG_METADATA.md) adds SHA-gated actual Mazda header/identity checks and independent length/sum mask enumeration; historical VW/Toyota comparisons reviewed, no new binaries. Unknown tag semantics unresolved; CI pending.

Offline #97 passed. [IAP version metadata reader](research/recovery/N12_IAP_VERSION_METADATA.md) confirms memory read helper and bounded length format, adds future backup metadata report and synthetic length tests. Actual loader version/compatibility remain unknown; CI pending.

Offline #98 passed. [Scheduler session and freshness audit](research/recovery/N12_SCHEDULER_FRESHNESS.md) adds session generation, timestamp guards, restart/stale input tests and target ABI object size reporting. CI pending; no measured resource savings or physical verification.

Offline #99 passed; Cortex-M4 static BSS 1216 B and scheduler text 9198 B. [Resource baseline and key silence](research/recovery/N12_RESOURCE_KEY_SILENCE.md) adds optional source timeout, retained batch invalidation and stack reporting; new CI pending.

Offline #100 passed: BSS 1232 B, scheduler text 9382 B, stock batch enqueue static frame 144 B. [UART batch staging audit](research/recovery/N12_UART_BATCH_STACK.md) reduces temporary array 98 to 14 bytes, retains atomic batch publication, adds 65536 ring cases. New CI pending; measured stack savings not yet confirmed.

Offline #101 passed: BSS 1232 B, scheduler text 9398 B, UART batch static stack frame 56 B (previously 144 B). [CAN ring copy reduction](research/recovery/N12_CAN_RING_COPY.md) adds direct slot publication and borrowed consumer with 131072 decoding cases and fault flush test. New CI pending; target savings and latency not yet measured.

Offline #102 passed: BSS 1232 B, scheduler text 9006 B, step frame 176 B (previously 256 B). [LCD snapshot output storage](research/recovery/N12_LCD_SNAPSHOT_STORAGE.md) introduces direct output helper, retains legacy API and adds 6656 equivalence cases. New CI pending.

Offline #103 passed: BSS 1232 B, scheduler text 8982 B, event static frame 232 B (previously 288 B). [Recovery batch storage reuse](research/recovery/N12_RECOVERY_BATCH_STORAGE.md) generates directly into existing retained storage, adds seven-message backpressure regression. New CI pending.

Offline #104 passed: BSS 1232 B, scheduler text 9690 B, step 104 B, ADC 56 B, LCD event 152 B. [Optimized core audit](research/recovery/N12_CORE_LOAD_AUDIT.md) consolidates simultaneous preflight faults, rejects invalid timeout and adds 10000-step synthetic load regression. CI pending; physical timing/recovery remain open.

Offline #105 passed. [Scheduler bounded deferral](research/recovery/N12_SCHEDULER_DEFERRAL.md) allows parse-only RX under TX backpressure, per-channel ADC tick dedup and optional fail-closed deferral deadline. CI pending; no measured physical cadence or deployment.

Offline #106 passed. [Bench readiness checkpoint](research/recovery/N12_BENCH_READINESS.md) cross-checks candidate clocks/peripherals/IRQ and adds stable register readback rejection before activation, with lost-write mocks. New CI pending; exact MCU, electrical and recovery gates remain open.

Offline #107 passed. [Startup activation fault audit](research/recovery/N12_STARTUP_ACTIVATION.md) checks source enable readback before IRQ unmask, adds distinct activation error and fault/reset tests, defines bench evidence record. New CI pending; no physical measurements.

Offline #108 passed. [Source shutdown readback](research/recovery/N12_SHUTDOWN_READBACK.md) adds per-control disable diagnostics, reset-only recovery after failed stop and all 15 combined stuck-control mock scenarios. CI pending; bench admission checklist remains unfulfilled.

Offline #109 passed. [Offline consolidation](research/recovery/N12_OFFLINE_CONSOLIDATION.md): BSS 1244 B, scheduler text 9502 B, step frame 112 B. Bench evidence record validator and blank template added; new CI pending. Resume evidence-backed Mazda functional research rather than speculative micro-optimization.

Offline #110 passed. [BK motion evidence](research/can/N12_BK_MOTION_FRESHNESS.md) reviews 201 versus stock 400, adds isolated fresh motion read and exhaustive BE word tests. No new capture or calibrated target speed/RPM; CI pending.

Offline #111 passed. [BK door source arbitration](research/can/N12_BK_DOOR_ARBITRATION.md) documents shared UART40 source ordering and adds 32768 dual-order cases. Trunk/hood physical mapping remains unknown; CI pending.

Offline #112 passed. [BK ambient and climate read boundary](research/display/N12_BK_AMBIENT_READ.md) adds independent fresh ambient candidate, raw half-step helper and 65536 source pair tests. Physical calibration unresolved; CI pending.

Offline #113 passed. [BK steering key routing regression](research/recovery/N12_BK_KEY_ROUTING_REGRESSION.md) adds six selector4 keys under both gates, held-repeat and release/loss checks. Physical source and INFO/reset behavior unresolved; CI pending.

Offline #114 passed. [BK LCD text ownership](research/display/N12_BK_LCD_TEXT_OWNERSHIP.md) adds text-only disable and 3328 layer isolation/restoration cases; shared INFO/control bit policy unchanged. CI pending; physical output unverified.

Offline #115 passed. [Passive BK observer integration](research/can/N12_BK_RECOVERY_OBSERVER.md) adds vehicle state to recovery and fault invalidation; no new UART commands. CI pending.

Offline #116 passed: BSS 1344 B, scheduler text 10114 B, step frame 120 B. [BK typed snapshot](research/can/N12_BK_TYPED_SNAPSHOT.md) adds per-source freshness, lifecycle read gate and all 512 mask tests; CI pending.

Offline #117 passed. [Mixed BK replay](research/can/N12_BK_MIXED_REPLAY.md) adds 20000 synthetic ordered frames and stock model UART/CAN/SPI equivalence checks. Actual archived capture replay remains open; CI pending.

Offline #118 passed. [SHA-pinned public BK replay](research/can/N12_BK_PUBLIC_REPLAY.md) adds separate capture workflow, session resets and model equivalence checks; actual download/replay pending CI.

Offline #119 and public replay #1 passed: 14292 MS frames, 7 sessions, 29088 identical UART bytes, no candidate mismatch. [Replay coverage boundary](research/can/N12_BK_REPLAY_COVERAGE.md) adds per-source assertions and highlights 3535 short 401 frames; new CI pending.

Offline #120 and public replay #2 passed. [Short 401 receive semantics](research/can/N12_BK_SHORT_401.md) corrects DLC1..8 presence and zero-fill status, adds 524288 cases. New CI pending; no physical INFO fix demonstrated.

Short 401 offline and public replay passed (49082286906/49082286917). [Distinct INFO gates](research/display/N12_BK_INFO_GATES.md) adds opt-in independent timed host gate and overlap tests. CI pending; physical INFO unverified.

Public replay 49082916442 passed; offline 49082916408 failed on signedness in the new adapter test (-Werror=sign-compare). Correct expected boolean type to int; no runtime changes. Retry pending.

Signedness retry passed (49083151081/49083151080). [Offline firmware gesture recognizer](research/display/N12_BK_FIRMWARE_GESTURES.md) adds isolated abstract MODE/PREV/NEXT actions, timing and cancellation tests. Runtime integration deferred; CI pending.

Gesture recognizer offline and public replay passed (49083632027/49083632034). [Gesture shadow integration](research/display/N12_BK_GESTURE_SHADOW.md) observes qualified ADC4 without changing key delivery or executing requests; CI pending.

Gesture shadow offline and public replay passed (49090084092/49090084072). [Exclusive gesture ownership](research/display/N12_BK_GESTURE_EXCLUSIVE.md) adds opt-in sole ADC4 routing with atomic media pairs and abstract INFO actions; CI pending.

Exclusive gesture CI passed (49099106924/49099106868). [INFO pulse delivery boundary](research/display/N12_BK_INFO_PULSE.md) adds explicit NEXT-only candidate pulse with acknowledged model output and neutral gap; CI pending.

INFO pulse CI passed (49099296043/49099296060). [Integrated INFO candidate regression](research/display/N12_BK_INFO_INTEGRATION.md) adds 100 recovery ADC/output/backpressure/fault cases; CI pending.

Integrated INFO CI passed (49105069531/49105069532). [INFO candidate deadline](research/display/N12_BK_INFO_DEADLINE.md) adds distinct recovery fault and natural LCD phase/wrap regression; CI pending.

INFO deadline CI passed (49111751772/49111751880). [Full scheduler INFO coexistence](research/display/N12_BK_SCHEDULER_INFO.md) adds lifecycle scheduler regression with climate/door and backlog fault; CI pending.

Full scheduler INFO CI passed (49111889342/49111889266). [INFO outcome accounting](research/display/N12_BK_INFO_OUTCOMES.md) adds session counters and distinct expiration/cancellation semantics; CI pending.

INFO outcomes CI passed (49112020640/49112020621). [PREV/RESET stock evidence](research/display/N12_BK_PREV_RESET_EVIDENCE.md) pins UART06 opcodes and narrow mode-store scan; physical PREV/reset unresolved; CI pending.

Stock INFO evidence offline 49112265363 passed; public replay not triggered. [Long INFO pulse model](research/display/N12_BK_RESET_MODEL.md) adds isolated long timing option and additional stock store provenance; RESET dispatch remains disabled; CI pending.

Long pulse CI passed (49112583502/49112583355). [Trip page qualification boundary](research/display/N12_BK_TRIP_PAGE.md) separates externally observed page from CAN400 values and adds isolated reset eligibility tests; CI pending.

Trip page CI passed (49158883653/49158883589). [Local LCD numeric source selection](research/display/N12_BK_LOCAL_PAGE.md) adds isolated bidirectional mode selection and raw source/threshold regression; CI pending.

Local page CI passed (49222066759/49222066802). [Stock numeric rendering](research/display/N12_BK_NUMERIC_RENDER.md) adds isolated modes1..4 renderer and ownership/HVAC regression; CI pending.

Numeric rendering CI passed (49225674366/49225674269). [Local numeric LCD composition](research/display/N12_BK_LOCAL_LCD.md) joins qualified snapshot and fresh local numeric data in isolated helper; CI pending.

Local numeric composition CI passed (49266218001/49266218010). [Local clock and gesture route](research/display/N12_BK_LOCAL_CLOCK.md) adds clock rendering and isolated five-mode controller; CI pending.

Local clock CI passed (49351427807/49351427661). [Local LCD scheduler integration](research/display/N12_BK_SCHEDULER_LOCAL.md) adds opt-in exclusive local route and UART85 clock dispatch; CI pending.

Local scheduler CI passed (49356995886/49356995824). [BK raw signal consolidation](research/can/N12_BK_RAW_SIGNALS.md) adds fresh raw field accessor and public counter continuity regression; CI pending.

BK raw signals CI passed (49380848642/49380848594). [Independent body source evidence](research/can/N12_BK_BODY_SOURCES.md) retains separate fresh 433/43E masks and disagreement without modifying stock arbitration; CI pending.

Independent body evidence CI passed (49385903143/49385903164). [CAN dispatch consolidation](research/can/N12_BK_DISPATCH_CONSOLIDATION.md) removes unused diagnostic runtime state, shares slot/freshness logic and audits all stock ID/DLC acceptance boundaries; CI pending.

CAN consolidation CI passed (49399343642/49399343618). [Shared LCD rendering and rearm storage](research/display/N12_BK_SHARED_RENDER.md) eliminates duplicate render logic and reuses fault-boundary batch storage; CI pending.

Shared renderer CI passed (49399611531/49399611572). [Gesture edge routing cleanup](research/display/N12_BK_GESTURE_EDGES.md) separates fresh edges from retained diagnostics; CI pending.

Gesture edge CI passed (49400621872/49400621990). [Single LCD snapshot composition](research/display/N12_BK_SINGLE_SNAPSHOT.md) eliminates second frame copy and adds ordering equivalence regression; CI pending.

Single snapshot CI passed (49471300674/49471300675). [Scheduler endurance](research/recovery/N12_BK_ENDURANCE.md) prevents invalid ADC freshness renewal and adds repeated lifecycle/fault regression; CI pending.

Scheduler endurance CI passed (49474387524/49474387532). [Lifecycle-wide discontinuity preflight](research/recovery/N12_BK_LIFECYCLE_LOSS.md) prevents retained TX retry on direct RUN entry after CAN/UART loss or missing LCD base; 86 direct fault cases and six local regression executables passed. Full CI pending; physical recovery remains unverified.

Lifecycle loss CI passed (49703862122/49703862174): ARM BSS 1408 B, scheduler text 12002 B, step frame 88 B, lifecycle event frame 160 B. [Long-session freshness](research/recovery/N12_BK_LONG_SESSION.md) prevents old receipt, clock and gesture data from reviving after complete timer wrap; full-range session, 512 expiry masks, six held-key cases and 13 local tests passed. No new state fields; remote CI/resources pending.

Long-session freshness CI passed (49704344551/49704344561): ARM BSS 1408 B, scheduler text 12242 B, step 88 B, LCD event 160 B, recovery service 32 B. [Core-only profile and bench admission](research/recovery/N12_BK_CORE_PROFILE.md) excludes integrated experimental gestures/pulse/local numeric routes in an explicit build profile, preserves full research and common safety checks. Local exact 267033-byte synthetic trace parity passed; full CI/ARM comparison/public trace parity pending. Hardware remains unqualified.

Core profile CI passed (49780737700/49780737665): identical synthetic/public traces 267033/338670 bytes. ARM full/core BSS 1408/1344 B, scheduler text 12242/10782 B, step 88/112 B, event 160/152 B, recovery service 32/48 B. [Offline handoff and target evidence plan](research/recovery/N12_BK_HANDOFF.md) records resource tradeoffs, staged stop criteria and prioritized target capture matrix; bench report rejects mixed physical-unit labels, local synthetic checks passed. Offline candidate baseline established; physical qualification and authorization remain blocked. New documentation/tool regression pending.

Offline handoff CI #150 passed (49783142241). [Physical header continuity and programmer-free route](research/recovery/N12_NO_PROGRAMMER_ROUTE.md) records user-reported unpowered SWD-compatible pin mapping; exact MCU, voltage, protection, loader and recovery remain unresolved. Stock updater version/configuration observation is next; no device writes or purchase assumed. CI pending for documentation checkpoint.

Physical continuity CI #151 passed (49789598176). [Stock updater file discovery](research/recovery/RAISE_UPG_DISCOVERY.md) independently verifies Raise company 2, ordered root list, first filename containing .upg under raise/, and positive-dialog immediate start. User reported 38400 and installed updater; actual firmware/recovery gate remains open. Documentation-only CI pending.

UPG discovery CI #152 passed (50159700715). [Updater transport/privilege audit](research/recovery/RAISE_UPG_DISCOVERY.md#installed-updater-transport-and-privilege-audit) confirms system-UID manifest, external native serial library dependency and MT8163 port-selection discrepancy against stock AutoCAN. Device observations required; no raw UART access or flash. Documentation CI pending.

Updater transport CI #153 passed (50160213083). [First update preparation](research/recovery/N12_FIRST_UPDATE_PREPARATION.md) integrates independent 433/43E evidence in the stock lifecycle, fixes full-wrap freshness in separate candidate transports, and adds SHA-bound read-only original UPG comparison. 54 local C executables plus full/core trace parity and comparison test passed. ARM ABI/public replay CI pending; no modified flash image or qualified recovery.

First-update source CI #154 passed (50162401129); public replay passed (50162401177). [Exact observer boundary and placement audit](research/recovery/N12_OBSERVER_SITE_AUDIT.md) verifies original call and table bytes; 131072 dispatch-boundary and 131072 passive C cases passed locally. No 24-byte uniform fill run, no qualified flash/RAM placement, no modified image. New regression pending.

Observer site CI passed (50168893370/50168893410). [Cross-image extent and backup gap](research/recovery/N12_CROSS_IMAGE_EXTENT.md) verifies 95868-byte original VW N12 payload, matching Mazda reset-tail and marker conventions and independent scatter extent; 74080-byte larger genuine package is evidence of format capacity, not same loader or Mazda acceptance. Backup audit distinguishes all-FF/zero/mixed matching pages. Both original local checks passed; new CI pending; no modified image.

Cross-image extent CI passed (50176573004). [Updater transfer limits](research/recovery/RAISE_UPDATER_TRANSFER_LIMITS.md) verifies 24-bit host offsets, response length overflow at N=252..255, ignored file-load boolean at start, and exact DEX anchors on original APK. Host's 64 KiB boundary is not a demonstrated restriction; loader/recovery remain unqualified. Local self-test passed; CI pending. No installation image.

Pinned stock IAP reverse batch: [header, state, recovery and protocol mismatch](research/recovery/N12_STOCK_IAP_REVERSE.md). Baseline and prior six commits: all 9 CI runs returned succeeded. New local original-dump audit and 32768 bit-permutation regression passed. Resolved historical TAG as transformed key/check byte, 56 mandatory identity positions, exact 116 KiB numerical destination bound, marker 6/0x61 startup behavior. Pinned loader requests selector 02 while archived host expects 08; final-block failure fallthrough and post-write range check need further audit. Actual physical loader/host compatibility remains unresolved. No flashable images, device operations or production changes. New CI pending.


[Stock IAP control-flow audit](research/recovery/N12_IAP_CONTROL_FLOW.md): baseline [CI passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/50253181843). Restricted branch analysis against the exact pinned loader covered 2816 state/event combinations (25 active) and 128 retry cases. Marker 6/0x61 blocks initial handoff but not the delayed countdown; exhausted writes can still reach accepted received-length/sum checks. No final pre-write bound demonstrated. Actual installed loader and independent recovery remain unresolved. Check CI for this revision.

[Stock vehicle output paths](research/hardware/RAISE_VEHICLE_OUTPUT_PATHS.md): exact pinned CAN433/39E/79D -> EB2 -> delayed PB0 path, direct 79D PC13 branch, separate 285/401 ED flags and reset output levels. 524288 local flag checks plus threshold/gate/reset/SHA passed; physical ACC/REVERSE/ILL assignments and external connector pinout remain unverified. CI pending. No device writes or installation image.

[First-update relocatable object](research/recovery/N12_FIRST_UPDATE_OBJECT.md): user selected Raise existing adapter firmware. Versioned foreground passive observer source, 131072 boundary cases and lifecycle tests passed locally (120-byte state, 74-byte snapshot host ABI). CI compiles and packages only non-flashable ARM REL object with size/stack/relocation report, following the full regression. Physical identification, recovery, placement, stock integration and reporting remain open; no .upg, installation image or hardware writes.

## IAP outbound frames

[18 direct frame sites](research/recovery/N12_IAP_TX.md) verified on the pinned third-party loader. No general readback identified. Installed V0112 recovery remains open.

The six 7D call sites cover seven change-report fields. A shared sender at 0768 accepts either five or three bytes. The regression includes the incoming branch.

[7D initialization and dispatch](research/recovery/N12_IAP_TX.md#origin-and-scheduling-of-7d) trace all seven pairs to startup data. Five comparisons run on every eligible visit and two alternate. Runtime producers remain open. The offline model covers 256 phase/mask combinations and 60 byte mutations.

[Revision evidence](research/recovery/N12_REVISION_EVIDENCE.md) records both V0113 version tags and the target identity gap. V0112 backup remains outstanding.

[Target log verified](research/recovery/N12_REVISION_EVIDENCE.md#target-log-verified-on-2026-12-20). The debug ID matches the N32G432 reference. The runtime tag is MZD-RZ-05-0112-N12. Board and loader equivalence remain unverified.

## Actual V0112 stock backup

[Owner backup and reference comparison](research/recovery/N12_OWNER_V0112_BACKUP.md): two complete 131072-byte passes, all 256 CRC-checked log blocks and full SHA verified. Loader byte-identical to reference. Confirmed actual 08002D26 observer edge and all 15 dispatch IDs. Backup acquisition milestone complete. Restore, linked placement and physical validation remain open.

## V0113 development starts

User selected V0113 as firmware baseline. [V0113 integration package 1](research/recovery/N12_V0113_DEVELOPMENT.md) adds an unlinked Cortex-M4 foreground bridge and context adapter around the passive telemetry observer; no stock behavior changed. Prior CI [passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/50618659454). New CI pending. The owner V0112 is recovery reference; no installation image or device operation. GitHub/Actions only.

Package 1: [public replay passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/50620890129). [Offline run](https://github.com/14vvp93/mt8163_canbus/actions/runs/50620890137) passed all tests and confirmed the two Thumb relocations, but artifact script contained an unmatched quote in a generated symbol check. Corrected only packaging script; rerun CI.

Package 1 packaging correction [passed CI](https://github.com/14vvp93/mt8163_canbus/actions/runs/50621048476). [Package 2](research/recovery/N12_V0113_CONTEXT_REPORT.md) adds actual shared foreground context, a candidate TIM4 pending-clear call bridge and 200-tick BK UART reporting (stock priority, no new ID). CI validates source anchors, REL partial link, clock/freshness and enqueue behavior. Actual placement, restoration, stock integration and physical UART negotiation remain unqualified.

Package 2 [public replay passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/50621747299); [offline tests passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/50621747304) including new context/report test, but CI packaging stopped on missing ld.lld. Resolve installed version or install lld in Actions, then rerun. No firmware source change.

Package 2 linker correction [passed CI](https://github.com/14vvp93/mt8163_canbus/actions/runs/50621924236). [V0113 package 3 foreground boundary](research/recovery/N12_V0113_FOREGROUND_REPORT.md) adds SHA-bound startup/foreground edge audit and guarded TX descriptor adapter with regression. New CI pending; actual startup, absolute placement, physical queue ownership and restoration remain unqualified.

Package 3 [public replay passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/50622525171); [offline](https://github.com/14vvp93/mt8163_canbus/actions/runs/50622525226) passed host regressions and ARM partial link but the new startup reachability assertion failed. Corrected the read-only audit to separate linear candidates from proven foreground edges. Startup remains unqualified; no runtime code change.

Package 3 correction [passed CI](https://github.com/14vvp93/mt8163_canbus/actions/runs/50622720334). [Package 4 dry-run placement](research/recovery/N12_V0113_PLACEMENT_REPORT.md) measures real ARM REL allocated sections against SHA-pinned full V0113 reference, validates footprint, alignment, candidate FF span and bridge numerical range. CI pending. No placement approval, linked executable or flashable image.

Package 4 first pass [CI passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/50623186968): 3320 Flash B, 142 RAM B, 46 reference FF pages, one raw RAM reference. Add freestanding compiler zeroing helpers, strict unresolved-symbol check and alternate RAM span reference report; rerun CI. No placement approval.

## V0113 package 9 — functional trial

Baseline `de010cdf` [integration CI passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/50654810958); `793734c` [also passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/50654602840). [Functional integration](research/recovery/N12_V0113_PACKAGE9_FUNCTIONAL.md): real dequeued UART control shape (checksum stripped), separate compile profiles, qualified target activation, autonomous fresh-401 gate, short MODE media route and enqueue-confirmed INFO timing. Actual session/observer/queue regression added. Package CI passed: [integration](https://github.com/14vvp93/mt8163_canbus/actions/runs/50656414626), [offline regression](https://github.com/14vvp93/mt8163_canbus/actions/runs/50656414650), [BK replay](https://github.com/14vvp93/mt8163_canbus/actions/runs/50656414712). Active profile 5612 Flash bytes / 232 BSS bytes; independent UPG decode passed. Target-wrapper host regressions added in the follow-up; new CI pending. No installation artifact or target operation. Mazda6 repository added as related evidence, not direct BK signal mapping.


[2007 BK consolidated CAN reference](research/can/MAZDA3_BK_2007_CAN_REFERENCE.md): new 2007 HS observations and AiM 2004–2009 CAN_J68C profile XML/DBC (39 channels). Records MS/HS field maps and uncertainties, including new candidate HS fuel level, load, timing, pressure, steering and ABS fields. Converted external DBC has invalid endianness/length assumptions and is not imported. Target trims and calibration remain open. Research documentation only; preceding 0ccc4855 CI all three succeeded; check new CI if triggered. No APK/firmware changes.

[Global BK LCD evidence](research/display/MAZDA3_BK_LCD_GLOBAL_RESEARCH.md): OEM 2007 manual establishes clock rounding on long INFO/SET, reclassifying owner 06 00 80 experiment as INFO-consistent (short page change still unverified). Independent 28F INFO/CLOCK capture and text-generation toggle, competing LCD writers, facelift diagnostics/TNS hardwire, OEM resistive wheel switch table, sibling-only MS IDs and alternate HS cruise evidence. Prior [offline CI #280](https://github.com/14vvp93/mt8163_canbus/actions/runs/50835261610) passed. Research-only; check next CI. No firmware/APK changes.

[Short INFO wire lifecycle](research/display/N12_BK_INFO_WIRE_LIFECYCLE.md): actual owner AutoCAN APK 1.0.1.20260206 native active-profile INFO touch body 05 06 00 80/00, separate 401 presence latch and ADC inhibit, real LEN04 stereo command and fixed test baseline omission. BK capture 401 DLC1 10 is not a proven ACK; BL enum not imported. New bounded UART dequeue audit pending CI. Baseline e5c0404 both CI succeeded (50838752859/50838753066). No APK or firmware modifications. Physical ON condition, host overlap and wire state pending.

[UART short-body result](research/display/N12_BK_INFO_WIRE_LIFECYCLE.md#6-confirmed-short-body-defect-full-reverse-ci-50840359256): [full reverse CI](https://github.com/14vvp93/mt8163_canbus/actions/runs/50840359256), [offline](https://github.com/14vvp93/mt8163_canbus/actions/runs/50840359240) and [integration](https://github.com/14vvp93/mt8163_canbus/actions/runs/50840359139) passed. Verified actual V0113 dequeue copies exactly N into persistent output and does not clear tail; 06 reads absent P1 from 20000D0C on LEN04 stereo command. Previous longer body controls retained bit; not measured on user's unit. Research docs only; no APK/firmware changes, no live test.

[TripComputer baseline trial](research/display/N12_BK_INFO_BASELINE_TRIAL.md): preceding bab9206e [integration](https://github.com/14vvp93/mt8163_canbus/actions/runs/50858138163), [offline](https://github.com/14vvp93/mt8163_canbus/actions/runs/50858137990), [replay](https://github.com/14vvp93/mt8163_canbus/actions/runs/50858137974) passed. Source-matched BK D4 20/28/20 only within the gated functional mode; release text at first INFO action. Native page response not verified. New CI pending; no deployment.

[Center-text correction](research/display/N12_BK_INFO_BASELINE_TRIAL.md): owner explicitly confirmed left trip values and separate center label. Prior 7a121f30 CI [integration](https://github.com/14vvp93/mt8163_canbus/actions/runs/50859035773), [offline](https://github.com/14vvp93/mt8163_canbus/actions/runs/50859035746), [replay](https://github.com/14vvp93/mt8163_canbus/actions/runs/50859035942) passed. Supersede the entry-only assumption; single mode flag controls the label, independent of INFO. New target test checks NEXT/reset persistence and exit/timeout/gate-loss restoration. No deployment; new CI pending.

[Manual short-MODE exit](research/display/N12_SIMPLESOFT_SETTINGS_MODE.md#immediate-manual-exit-owner-requirement): preceding e86e9cfd [integration](https://github.com/14vvp93/mt8163_canbus/actions/runs/50859591707), [offline](https://github.com/14vvp93/mt8163_canbus/actions/runs/50859591670), [replay](https://github.com/14vvp93/mt8163_canbus/actions/runs/50859591701) succeeded. BK mode recognizer now consumes short MODE to exit; long MODE enters or stays active; normal media restored and INFO queue cancelled. Keep idle expiry at 10 s. Exhaustive gesture regression and target route tests updated. CI pending; no deployment.

[PJCAN integration trial](research/display/N12_PJCAN_INTEGRATION.md): isolated D4 edge-toggle and passive typed fields; diagnostic decoder adds raw temperature channels and corrected restraint bits. Baseline c186b7c [integration](https://github.com/14vvp93/mt8163_canbus/actions/runs/50860331418), [offline](https://github.com/14vvp93/mt8163_canbus/actions/runs/50860331266), [replay](https://github.com/14vvp93/mt8163_canbus/actions/runs/50860331544) succeeded. All four source CI checks [passed](research/display/N12_PJCAN_INTEGRATION.md#validation-result) (offline, integration, public replay and APK); automatic UPG export gated on independent recovery verification and explicit manual approval. No hardware operation.

Owner requested this specific experimental PJCAN INFO UPG. One-time bench packaging exception; recovery remains unverified, no deployment approval, no hardware operations. Includes candidate-size-specific updater and SHA256 validation; see [PJCAN integration](research/display/N12_PJCAN_INTEGRATION.md#owner-requested-individual-bench-export). CI pending.


[Independent INFO foreground owner](research/display/N12_INFO_FOREGROUND_OWNER.md): 59910668 passed all three checks. Replaces active scheduler overlay with dedicated 250-tick queue service, one/four high frames and explicit release, retains qualified stock arbitration and center label. Pending CI and physical native trip page verification; no deployment.

[PJCAN edges with autonomous sender](research/display/N12_PJCAN_AUTONOMOUS_EDGES.md): field #121 native switching failed; retain independent queue service and change release A0 to 20. Distinguish release vs idle in existing diagnostics. CI pending; no deployment.

[PJCAN initial state trial](research/display/N12_PJCAN_INITIAL_STATE.md): #122 integration, #342 offline and #84 replay passed. Normalize qualified stock 28F startup CHANGE and clock format; autonomous A0/28/A0. New CI pending; no export/deployment.

[PJCAN scheduler timing](../research/pjcan/README.md): d6a6610 integration #123, offline #343 and replay #85 passed. Previous archive shows deadline increment 0xEA60=60000; targeted RV32C timebase/caller recheck pending. No Raise firmware changes.

[Bounded LCD scheduler](research/display/N12_PJCAN_LCD_SCHEDULER.md): archive timing #6–8 passed; 100-tick grouped scheduler, independent 250/1000-tick INFO holds, per-ID text arbitration. New CI pending; no deployment.


[Owner Raise capture audit](../research/captures/raise-20261222-latest.csv): owner reports working clock settings, no trip-page advance, and long NEXT rounds/resets clock. Raw capture archived; automated frame-by-frame audit pending. No firmware changes.

[Raise owner capture results](research/display/N12_RAISE_OWNER_CAPTURE.md): 28F payloads and long/short INFO delivery confirmed, ignition ON, no change in 400; direct SimpleSoft reset comparison pending. Capture audit and offline regression passed. No firmware changes.

Direct comparison complete: [Raise/SimpleSoft evidence](research/display/N12_RAISE_OWNER_CAPTURE.md#direct-comparison-with-working-simplesoft-reset); extra 50C, different 501/511 and 401, 292 cadence mismatch, 295 matches. Both workflows passed. Unknown frame meanings not assigned; no firmware change.

[Multi-capture state/source audit](../.github/workflows/bk-capture-state.yml): archived six earlier owner captures losslessly; correlate 50C/501/511 with control frames, 401 state and LCD group phase; cross-check recovered original descriptor and CAN dispatch evidence. Pending CI. No runtime changes or CAN transmission.

[Multi-capture group trial](research/display/N12_BK_LCD_GROUP_TRIAL.md): source audit, offline and integration passed. Periodic 50C/501/511 unqualified; direct 292 group mismatch confirmed in three SimpleSoft captures. Add exact unchanged 292 to active group with per-record accepted ownership. Source regression pending; no deployment.

[LCD startup and Settings sequence](research/display/N12_BK_LCD_STARTUP_TRIAL.md): preceding beef1e90 offline and public replay passed; integration failed before active link on stale group-count assertion. Startup clear, 20/A0 transition and ordering regression added; fixed-size link and CI pending. No physical qualification.

CI #141: offline #368 and public replay #98 passed; target host regressions passed (including startup and menu ordering), then active link failed at 236 bytes over the fixed 6144-byte region. Enable per-function/data sections and garbage collection for the active link, keeping explicit roots for all six stock hook destinations and all previously required symbols. No source behavior or size boundary changed; rerun all validation.


## Minimal Trip V003

V001/V002 flashed but LCD stayed blank. V003 switches to original V0113 reset/scatter/clock/ADC/CAN initialization with a minimal custom foreground; see [V003 design and evidence](research/hardware/MINIMAL_TRIP_V003.md). Build and physical acceptance are distinct gates. No other features added.

## GitHub firmware feed
Experimental release publishing and Android download/size/SHA checks added; CI and physical verification pending. Existing UART update and recovery gates retained. Public GitHub access required. Stable channel, persistent archive and device version detection not implemented.
