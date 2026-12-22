# Roadmap

**Current priority (user decision):** develop stock-preserving application firmware from the exact V0113 baseline. Retain verified V0112 as the recovery reference. Follow the [V0113 integration package](research/recovery/N12_V0113_DEVELOPMENT.md); historical reverse work remains evidence. Android development remains deferred.

1. Verify migrated offline regression workflow and fix every failure before new work.
2. Validate the recovered 1570 raw-byte renderer, trace the setpoint/ambient source and resolve signed physical interpretation (logical minus mapping and candidate integer layout now isolated, physical sign/decimal still unverified); integrate only qualified inputs into LCD snapshot. The raw-byte segment placement and sentinel paths are now implemented offline. The unified offline composition and input age policy are implemented; bounded SPI packet/transfer model added. Verify CI, then validate the recovered selector 1 and logical GPIO trace; identify auxiliary RAM runtime producers and physical timing (nominal scheduler caller recovered) before any target-specific driver. Continue HVAC flags and SPI transport audit. Do not guess physical meanings.
3. Resolve MODE/PREV/NEXT CAN source and gesture edge handling; 470 voice/telephone source and isolated 47B4 MODE routing recovered, but caller and physical INFO gate/PREV semantics remain unknown. Host configurable gestures and release/gate-loss lifecycle implemented offline. Portable Java key controller and action dispatch contract added; verify CI, confirm raw key source. Java work deferred by user. CAN nominal cadence and combined LCD foreground candidate service implemented; validate runtime observer integration and physical timing.
4. Prioritize firmware core, ordered RX delivery, CAN/SPI candidate scheduling and recovery qualification. New Android development is deferred until user requests it; existing JVM tests still run.
5. Confirm exact PCB/MCU, UART route, original application and bootloader, non-destructive backup/recovery route. No protection removal, erase, guessed SWD wiring, trial flash or installation image.
6. Only after separate user authorization and successful recovery qualification: bench validation, passive vehicle capture, calibrated decoding, hardware-in-loop checks.

See the imported original recovery gate in the research index. Physical hardware access remains the blocking prerequisite for deployment. Preserve evidence and report verified vs candidate interpretations.

## Offline consolidation checkpoint

See [N12 offline consolidation](research/recovery/N12_OFFLINE_CONSOLIDATION.md). Pause speculative micro-optimization; prioritize evidence-backed Mazda functionality and passive capture decoding. Hardware identity, backup/recovery and timing remain hard deployment gates. Android stays deferred.

## Consolidation profile checkpoint

[Core-only profile and bench admission](research/recovery/N12_BK_CORE_PROFILE.md): verify both profile regressions, byte-for-byte replay parity and ARM object resources before further implementation. Preserve experimental models for evidence; do not enable them automatically. The final feature set and physical interface remain conditional on actual MCU/PCB identity, recoverability and target captures. No hardware operation is implied by an offline pass.

## Current handoff

The core/full offline profile regression and exact replay parity passed. [Handoff and target evidence plan](research/recovery/N12_BK_HANDOFF.md) is the current actionable sequence. First confirm availability of the original physical adapter and existing board photos; then independently qualify electrical routing, read-only identification/backup, recovery and passive target observations under separate authorization. No arbitrary additional offline optimization packages, deployment artifacts or device writes without new evidence. Android remains deferred.

## Physical continuity checkpoint

[Programmer-free investigation](research/recovery/N12_NO_PROGRAMMER_ROUTE.md): five service pads now traced by user continuity. Prioritize stock version/configuration observation without update initiation; full backup and recovery remain gates. Defer equipment purchase while non-destructive observations remain available.

[Stock UPG search and confirmation](research/recovery/RAISE_UPG_DISCOVERY.md) is verified in original APK. Do not use confirmation to probe version or discovery; it can start a write. Continue with read-only manufacturer/configuration/log evidence; no flash image until recovery qualification.

## First update preparation

[Integrated vehicle evidence and UPG comparison](research/recovery/N12_FIRST_UPDATE_PREPARATION.md) is a source checkpoint. Prefer a stock-preserving first patch after actual recovery and memory qualification, not a speculative new HAL. Passive data only; no installation image emitted.

[Observer placement audit](research/recovery/N12_OBSERVER_SITE_AUDIT.md): no qualified flash or RAM insertion range; do not repurpose stock code/data or extend the UPG based on numerical gaps. Next actual target milestone is read-only identity, recovery and memory qualification; keep stock dispatcher and UART behavior unchanged until a compatible reporting path is qualified.

[Cross-image layout](research/recovery/N12_CROSS_IMAGE_EXTENT.md) corroborates larger original N12 packaging but does not resolve the Mazda loader limit. Use the enhanced backup report only after two genuine reads; do not assume matching FF pages are allocated. Next target milestone remains independent recovery qualification.

[Updater transfer limits](research/recovery/RAISE_UPDATER_TRANSFER_LIMITS.md) resolves host offset arithmetic, not loader acceptance. Prioritize obtaining actual serial path/version and independent recovery evidence rather than another speculative host or firmware experiment.

## Stock IAP evidence checkpoint

[Stock IAP reverse audit](research/recovery/N12_STOCK_IAP_REVERSE.md) replaces the previous missing-loader assumption for a SHA-pinned third-party candidate only. Header integrity, identity compare, application extent and marker paths are resolved at instruction level. Prioritize exact selector 02/08 compatibility, remaining IAP state/error branches, failed-write fallthrough and watchdog/reset analysis; do not repeat host offset experiments. Qualify the actual installed loader, serial exchange and independent recovery before any writing. The 116 KiB numerical boundary is not a permission to extend an image. Android implementation remains deferred.

[Stock IAP control-flow audit](research/recovery/N12_IAP_CONTROL_FLOW.md) identifies a delayed jump path despite saved update marker and an unchecked exhausted-write path. Prioritize non-destructive actual-unit version/loader identity and independent recovery. Next bounded static investigation: stock application-to-IAP entry and compatible host/version evidence. Do not treat completion indication as flash verification or perform fault injection on the installed adapter.

## First Raise firmware object

User selected Raise RZ-MZD05. Build the stock-preserving first-update passive module as [a relocatable object](research/recovery/N12_FIRST_UPDATE_OBJECT.md) before attempting a linked installation. No speculative full replacement HAL or active output routes. Actual recovery, placement and host compatibility remain hard release gates.

## Actual V0112 backup obtained

[Verified owner backup](research/recovery/N12_OWNER_V0112_BACKUP.md) closes the readback milestone. Prioritize the qualified restore path, actual V0112 memory and observer integration, stock-compatible reporting and first linked bench candidate. Do not repeat readback identification; preserve both original passes. Physical restoration is still unverified.

## Active development (V0113)

Package 1: relocatable foreground bridge, passive telemetry, CI validation. Next qualify memory/time/context, then the stock-compatible bounded reporting path. Preserve stock features and loader; restoration and bench qualification gate all installation artifacts.

Package 2: [shared context, timer and bounded UART report](research/recovery/N12_V0113_CONTEXT_REPORT.md). Next qualify startup and foreground service/queue hookup and placement; do not issue installation files before independent restoration qualification.

Package 3: [foreground owner and TX queue boundary](research/recovery/N12_V0113_FOREGROUND_REPORT.md). Audit original control flow, enforce descriptor and link gates in the candidate; next verify memory footprint and qualified physical owner/restore before linking an installation image.

Package 4: [concrete dry-run memory layout](research/recovery/N12_V0113_PLACEMENT_REPORT.md). Measure actual section footprint and exact V0113 reference span; use the report for qualification and real relocation/startup planning.

Package 9: [functional integration](research/recovery/N12_V0113_PACKAGE9_FUNCTIONAL.md). Verify the active trial CI and regressions; resolve any resource or behavioral failure before progressing. Finish software qualification, then bench recovery and physical test gates; keep installation output blocked until independent physical recovery is verified.

## External LCD evidence checkpoint

[Global BK LCD protocol](research/display/MAZDA3_BK_LCD_GLOBAL_RESEARCH.md): defer blind icon combinations; first resolve short INFO lifecycle under ignition ON, compare live passive 28F/401 and text-state cadence with working SimpleSoft if available. Long INFO clock rounding now matches OEM behavior; not proof of short-page switching. Keep target-specific CAN map separate from sibling candidates and analog controls. No active trial without separate authorization.

[Short INFO wire lifecycle](research/display/N12_BK_INFO_WIRE_LIFECYCLE.md): native owner APK command established. Verify ON versus ACC and pre-existing native INFO menu, then passive timed host/vehicle correlation. LEN04 UART tail retention is statically resolved; confirm actual occurrence and prior-body values before proposing writer arbitration; do not try other icon codes or fabricate 401. No APK or flash change authorized.

[TripComputer baseline trial](research/display/N12_BK_INFO_BASELINE_TRIAL.md): check all CI for the mode-scoped 20/28/20 candidate and center text persistence through INFO actions (restore only on exit, timeout or qualification loss). Keep PREV-long reset and NEXT-short advance as selected Raise mapping. Actual 28F/401 capture and recovery qualification remain the discriminating steps if page response is absent; no guessed DIS enable.

Manual exit: long MODE enters TripComputer, short MODE exits locally without a media/source event; normal media resumes on subsequent presses. Keep 10-second inactivity fallback and run both BK policy and target bridge checks before physical qualification.

[PJCAN integration trial](research/display/N12_PJCAN_INTEGRATION.md): verify both bit7 edge states, actual target queue and full regression. Preserve MODE and fresh 401 gate. Validate physical recovery before bench export, and verify native page movement and passive bus capture before considering additional INFO modifications. Diagnostic app exposes raw temperature and restraint candidates; pending live mapping, no new CAN TX.


[INFO foreground owner](research/display/N12_INFO_FOREGROUND_OWNER.md): verify offline, replay and integration runs and audit queue boundary. Only the exact qualified stock 28F record is suppressed during ownership; autonomous release and retry behavior tested offline. Next physical milestone is actual queue trace/observed page change on parked ignition ON after separate recovery/export qualification. Do not treat candidate timing as captured SimpleSoft data.

[PJCAN initial state trial](research/display/N12_PJCAN_INITIAL_STATE.md): qualify startup and both clock-format values in CI; verify actual physical 28F and LCD response after recovery/export gates.

[Bounded LCD scheduler](research/display/N12_PJCAN_LCD_SCHEDULER.md): qualify 28F/290/291 ownership and hold/release tests, then compare physical parked LCD and bus timing after recovery gates.

[292 grouping trial](research/display/N12_BK_LCD_GROUP_TRIAL.md): qualify all source CI; preserve working clock commands; test only the changed group after recovery/export authorization. Do not synthesize unidentified IDs.

[LCD startup trial](research/display/N12_BK_LCD_STARTUP_TRIAL.md): verify startup and group order, fixed Flash fit, stack and all CI before further source changes. Compare parked capture and native trip-page response only after recovery qualification. No new unqualified CAN IDs.
