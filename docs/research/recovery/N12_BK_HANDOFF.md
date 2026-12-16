# N12 offline checkpoint and evidence collection handoff

Target: Raise RZ-MZD05 / Pocket Link N12 in Mazda 3 BK 2007, ZJ-VE 1.4, manual, automatic climate control. Candidate baseline `bbe47e9` on main. Not a deployment release. Preserve the original working adapter/host until recoverability is established.

## Verified offline baseline

- [Offline regression #149](https://github.com/14vvp93/mt8163_canbus/actions/runs/49780737700) and [public capture replay #30](https://github.com/14vvp93/mt8163_canbus/actions/runs/49780737665) passed.
- Both profiles: 256 endurance sessions and 512000 foreground steps per profile; 20000 synthetic CAN records, 97634 matching UART bytes, 267033 identical complete test trace bytes.
- Public replay: 14292 MS-CAN frames across seven sessions; 8701 observed by the BK model, 5591 outside it, 3535 short 401, 5717 CAN and 12995 SPI candidates, 29088 matching UART bytes, 338670 identical complete trace bytes. The source is SHA-pinned and VIN fragments masked. Ordinal ticks are synthetic; stationary speed, absent 2A0/295/43E and incomplete signal variation limit coverage. No actual target adapter or vehicle execution.
- Core-only is the proposed first offline/bench profile; full research remains the default for existing tests and retains opt-in extensions. Final custom features still require separate qualification.

| Cortex-M4 object measurement | Full | Core-only | Core minus full |
| --- | ---: | ---: | ---: |
| Static BSS (budget object) | 1408 B | 1344 B | -64 B (-4.5%) |
| Scheduler object text | 12242 B | 10782 B | -1460 B (-11.9%) |
| Step static frame | 88 B | 112 B | +24 B |
| Lifecycle event static frame | 160 B | 152 B | -8 B |
| Recovery service static frame | 32 B | 48 B | +16 B |

Object measurements are not a linked application footprint, maximum nested/IRQ stack, latency or proof of capacity on an unidentified MCU. Smaller code increases two individual stack frames; no performance claim. Do not keep micro-optimizing absent measured need.

## Stage order and stop criteria

| Stage | Required record | Proceed only when |
| --- | --- | --- |
| 0. Identify one physical unit | Photos of both sides, connector and pad labels, visible markings, board/revision and unique local specimen label. Existing photos already supply most of this; identify whether the same unit is available. | No conflicting visual evidence; unpowered inspection only. |
| 1. Electrical and isolation qualification | Document independently confirmed net continuity, rails, interface direction/levels, isolation and qualified measurement setup. Five-pad assignments are **not** known; do not infer from header order. | Exact safe setup agreed and independently checked. Stop at unknown electrical routing. No guessed connections. |
| 2. Read-only identification and backup | After specific user authorization, an independently supported read-only method may establish exact MCU, flash layout and two independent complete reads. Preserve raw dumps locally, region hashes, revision/protection observations and method evidence. | Stop at unknown/protected access; no erase or protection/option-byte change. For the pinned 128 KiB reference, compare via the existing offline validator only if exact layout established. |
| 3. Recovery review | Original loader identity, known complete original contents, documented compatible recovery method and separately established restoration capability. An application UPG is not a full backup. | Independently qualified restoration route; matching dumps alone are not proof. No trial flash to discover recovery. |
| 4. Passive measurements of unmodified target | Only separately authorized and technically qualified passive acquisition; preserve original working system. Capture original interface activity and target signal observations listed below. | Reproducible paired source/reference observations, physical timing and boundaries; no injected messages or active firmware. |
| 5. Pre-deployment design review | Exact silicon/ABI, linked resource and nested stack assessment, driver/timing review, fault isolation, physical LCD/SWC mapping, recovery evidence and proposed acceptance plan. | Separate authorization and successful qualification before any installation artifact, hardware transmission or write. This checkpoint does not authorize them. |

Stage 0 is the only immediate user request proposed here. Use existing evidence rather than requesting duplicate photos if the board is unchanged. If stage 2/3 is blocked, preserve stock firmware and consider passive host-side decoding; never substitute a guessed bootloader. Review [PCB observation](../hardware/RAISE_N12_PCB_PHOTO_AUDIT.md), [recovery decision](N12_RECOVERY_DECISION.md), [backup validator](N12_BACKUP_VALIDATION.md) and [bench readiness](N12_BENCH_READINESS.md).

## Target capture matrix (planning only)

Record a timestamped event label, original source (vehicle MS-CAN or adapter UART), actual interface/frame timestamps if available, exact ID/DLC/payload and independent observed state. Keep private identifiers and raw captures local; share redacted copies only. For motion collect logs automatically or with a passenger; do not operate capture tools while driving. No CAN injection or change to original adapter.

| Priority | Existing evidence / candidate | Required independent observations |
| --- | --- | --- |
| P0 speed and RPM | 201 raw RPM and speed word; public sample stationary | Moving vs stationary, several independently measured speed/RPM values and direction of change; check actual MS-CAN availability and unit calibration. |
| P0 doors/trunk | 433/43E independent masks and stock UART40 arbitration; only limited 433 variation | Each door and trunk separately open/close, any available hood indication, then paired states; preserve both source masks and stock host result. |
| P0 ambient temperature | 433 byte arithmetic, sign/zero renderer unresolved | Independently known outside temperature values incl. natural negative/zero when possible, LCD indication and raw payload; do not assign scale from one point. |
| P0 climate and LCD | 2A0 raw arithmetic and LCD candidate; no public 2A0; SPI physical destination unverified | Original climate display and adapter output while setpoint/fan/airflow/AMB state changes one at a time; distinguish CAN text, physical LCD path, and optional SPI path. No assumption that SPI is populated. |
| P0 SWC and trip buttons | ADC classifier/callback evidence; 470 voice/telephone; MODE gate and abstract NEXT/PREV/RESET models | Original key action press/hold/release and raw observable signals; SRC and trip page transition/cycle; reset eligibility and actual receiver behavior separately. Do not assume all steering keys use CAN or ADC. |
| P1 lights/ignition/handbrake/reverse | 433/B3 candidate, 285 ignition; low beam unknown | Individual static states and normal controls with vehicle secured; distinguish low/high beam and hazard from left/right. |
| P1 restraints/fuel/A/C | 460/420/295; no public 295; counter not fuel level | Safe stationary observations and independent references; no unsafe restraint or driving experiments; distinguish counter, fuel level and flow. |

Next software work should be driven by new target evidence. Independent native UART/Android integration remains deferred. Evidence that changes the recommended profile or reveals a new defect is a reason to resume offline packages; repeated speculative packages without new evidence are not a deployment substitute.

## Evidence bookkeeping

Existing `tools/reverse/bench_record.blank.json` is all NOT_TESTED. Copy it locally, using one stable label for a specific physical unit in every measured entry's `board` field (not merely a product model). The checker now reports differing board labels as a conflict, even if all individual verdicts are PASS. It still cannot authenticate measurements, determine whether labels refer to a real identical unit, prove restoration or grant write authorization. Synthetic test covers mixing every category individually; the empty record remains blocked. No physical action performed.
