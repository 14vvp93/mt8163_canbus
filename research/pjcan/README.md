# PJCAN archival firmware: Mazda 3 BK INFO

Research date: 2026-12-21. Scope: original public PJCAN archives, read-only static analysis for interoperable Raise N12 firmware. No changes to the Raise firmware and no physical vehicle validation.

Additional receive-path and client capability research: [CAPABILITIES.md](CAPABILITIES.md).

## Acquired and validated images

Historical repository: https://github.com/PJ82RU/pjcan-app/commits/main/docs/firmware
Current distribution: https://github.com/PJ82RU/pjcan41-app/tree/main/docs/firmware

| Version | Upstream commit | Container | Decoded bytes | Chip ID | Result |
| --- | --- | --- | ---: | ---: | --- |
| 4.0.0.6 | ead8feb184abd79238bae1c1d8d0974ca33c7f47 | gzip | 1135136 | 0 | valid ESP32 app checksum |
| 4.0.2.47 | 6e7b5e9bcdd2afc6509e5ac4972633d8af300509 | gzip | 1065872 | 0 | valid ESP32 app checksum |
| 4.0.0.62 | 1c9e15803a648d82c6d545c7399dad5081847346 | gzip | 964080 | 5 | valid ESP32-C3 app checksum |
| 4.0.0.63 | 31a93c391eff5b76d2fddcb2eb0950b2f61dd64c | gzip | 1123248 | 5 | valid ESP32-C3 app checksum |
| 4.0.0.85 | 0bc6545b9186281180ca8eff2fb447379e0ba0e4 | encrypted distribution | 1085440 | — | entropy 7.99983; no ESP image header |
| 4.1.7.243 | dbf15f69982e989f232939dc061c540431c34e3e | encrypted distribution | 1187840 | — | entropy 7.99983; no ESP image header |

4.0.0.63 is the latest GZIP file found in the sampled public release history; the next firmware-changing commit lists an encrypted file. Uncompressed SHA-256: `5c85d381492b5c342305707983cb7c0738ce9a26d325ff09a6e520102cac14e7`.

Source at pinned release: https://github.com/PJ82RU/pjcan-app/tree/31a93c391eff5b76d2fddcb2eb0950b2f61dd64c/docs/firmware

2023 image has ESP-IDF v4.4.3 and paths indicating lolin_c3_mini and esp32-c3-canbus-arduino. Executable flash section is 0x42000020 (821060 bytes). Disassembled as RV32, not Xtensa. The initial run mistakenly used the related Xtensa tool for C3 IRAM; disregard that disassembly. The subsequent RV32 runs are the evidence below.

## Confirmed firmware logic

Chip 5 image 4.0.0.63:

- Constructor/reset at **0x42003992** initializes three standard CAN frames with IDs 0x290, 0x291, 0x28F (DLC 8). Their frame objects have a 40-byte stride. ID 0x28F is at this+88; payload starts at this+96.
- At 0x420039de..0x42003a28 it initializes two little-endian words 0x00000080 and 0x030000A0, then copies them into the third frame. Therefore **initial** 0x28F payload is `80 00 00 00 A0 00 00 03`. Same constants and ID in 4.0.0.62 (around 0x420039cc).
- Mapper starts at 0x42003a74. Bit-assignment helper at 0x42003948 clears the selected mask and sets it when the input is true.
- API LCD bit layout is independently visible in the historical source at [StructLCDValue.ts](https://github.com/PJ82RU/pjcan-app/blob/31a93c391eff5b76d2fddcb2eb0950b2f61dd64c/src/models/pjcan/lcd/StructLCDValue.ts) and [BluetoothStruct.ts](https://github.com/PJ82RU/pjcan-app/blob/31a93c391eff5b76d2fddcb2eb0950b2f61dd64c/src/components/bluetooth/BluetoothStruct.ts). The archived driver [can_frame.h](https://github.com/PJ82RU/esp32-c3-canbus/blob/b34eb307772df8f5abeb62b3789aebb5d4be1c6a/src/can_frame.h) supports the member layout. Historical app enum [TButtonExec.ts](https://github.com/PJ82RU/pjcan-app/blob/31a93c391eff5b76d2fddcb2eb0950b2f61dd64c/src/models/pjcan/button/TButtonExec.ts) defines distinct INFO press 13 and release 14 (these are API action IDs, not CAN IDs).

| API state | CAN bit (zero-indexed byte) | Evidence |
| --- | --- | --- |
| btnInfo, source bit 16 | D4 mask 0x08 | 0x42003bba..0x42003bca |
| btnClock, source bit 17 | D4 mask 0x10 | 0x42003bce..0x42003bdc |
| btnChange, source bit 15 | D4 mask 0x80 | 0x42003be0..0x42003bee |
| flgClock24, source bit 21 | D7 mask 0x02, complementary D7 mask 0x04 | 0x42003c2c..0x42003c50 |

**Crucial:** local button-state handler at 0x42003d88 takes a button selector and boolean state. Selector 1 sets API bit 16 (INFO) at 0x42003dee..0x42003df6. It then reaches 0x42003da2..0x42003dc0, which XORs API bit 15 with 1 and calls the mapping/update path. All listed button-command cases converge at that same toggle. This is a state-change toggle, not a constant 0x80 or simply an INFO/CLOCK mode bit. The historical dispatcher also branches on action value 14 at 0x42002d28..0x42002d2a, consistent with the archived app enum; the setter itself is unequivocal.

With all unrelated D4 states clear, if btnChange starts clear, the local handler produces D4 `20 → A8 → 20` for press/release. If btnChange starts set: `A0 → 28 → A0`. In both cases it toggles bit 7 on **both** edges. These are conditional deductions from the disassembly, not measured bus captures. The existing N12 0x28F builder independently holds/clears 0x08 but does not toggle 0x80 at both edges; this is a concrete hypothesis for the failed switch. The MANYA implementation instead keeps 0x80 set for the press and release (A8/A0); do not conflate the two implementations.

D7 is not constant 03: mapper rewrites bits 1 and 2 from the clock-format flag and its inverse; other clock bits are also dynamic. Given initial 03 and all other clock buttons clear, its output would be 05 when flag clear, 03 when set. Do not hard-code D7=03 or overwrite live fields without verifying the actual vehicle requirement.

The frame mapper updates payload before initial registration of three frames (calls to 0x4200133e at 0x42003c74, 0x42003c80, 0x42003c8c). The wrapper at 0x42003cac gates mapping on an object enable flag and unregisters if disabled. No 0x401 prerequisite appears in the local setter/mapper itself; full per-vehicle initialization and bus scheduler conditions must be considered separately. The registration routine at 0x4200133e stores frame object pointers in a ten-entry array; 0x420013ae iterates that array. The exact 0x28F cadence is not established. Some compressed control-transfer instructions are displayed as RV64 addiw by the raw objdump invocation; no timing claim is based on those suspect decodes. The verified explicit 32-bit operations and frame-copy loop are unaffected. Clock-format semantics inferred from named client flag.

## Proposed isolated Raise experiment

1. Preserve existing working MODE/menu, key interception, unrelated bits and timeout.
2. Test the INFO edge toggle (D4 mask 0x80 on press AND release, retain state for idle); confirm both frames reach the actual bus. Do not simultaneously change D7 or the 0x401 gate.
3. If needed inspect scheduling and gating via passive parked/stationary trace. Do not flash PJCAN binary into Raise: entirely different MCU/architecture.
4. Only consider D7/clock-format behavior after comparing captured live frames.

No new N12 UPG was produced; this is reverse-engineering evidence, not a claim of a fully verified fix.

## Reproduction

- [Archive verification run](https://github.com/14vvp93/mt8163_canbus/actions/runs/50869526052)
- [RV32 disassembly and immediate candidates](https://github.com/14vvp93/mt8163_canbus/actions/runs/50869755951)
- [Constructor and mapper details](https://github.com/14vvp93/mt8163_canbus/actions/runs/50869959988)
- [Bit mapping, edge toggle and registration trace](https://github.com/14vvp93/mt8163_canbus/actions/runs/50870324924)
- [Registration and caller checks](https://github.com/14vvp93/mt8163_canbus/actions/runs/50870581421)
- [Workflow](../../.github/workflows/pjcan-archive.yml)
- Previous [open INFO implementations](../../docs/research/display/N12_BK_INFO_OPEN_IMPLEMENTATIONS.md).

All compute used GitHub Actions. Public upstream files were downloaded on ephemeral runners, not copied into this repository. Only derived reports were saved as Actions artifacts.

## Scheduler timing follow-up (2026-12-22)

[RV32C trace](https://github.com/14vvp93/mt8163_canbus/actions/runs/50919970917) corrects the old RV64 compressed-call decoding. The common scheduler object is 0x3fc934f0: registration calls at 0x42003c74/80/8c and service caller 0x42003202 use the same pointer. Scheduler calls 0x4200f034, whose wrapper passes 1000 to a second routine, consistent with Arduino millis() (not micros()). At 0x42001404 it calls send wrapper 0x420012f6 (argument 250), advances the frame pointer when return is nonzero, and on zero writes current time +60000 to object+0x30, terminating this pass. Thus 60000 is a conditional pause, not a verified normal LCD period. Separate receive-side deadline +10 at 0x42001420. Do not set Raise interval to 60ms based on this constant. Further audit of send result, timer implementation and caller pending.

### Per-frame result

[Send wrapper](https://github.com/14vvp93/mt8163_canbus/actions/runs/50920219658) checks frame period at +0x20 (uint16), due at +0x24, and updates due to millis()+period at 0x42008158..0x42008170. Zero period bypasses this time check and proceeds to transmit; nonzero not-due returns true without sending. Send failure returns zero (0x42008138). Therefore common scheduler +60000 is error backoff, not normal frame cadence. The 250 argument at 0x420012fa is passed to the driver as a send timeout, not period. Timer routine divides the ESP system timer by 1000 at 0x4200f034; underlying IRAM tick reader shifts right four, consistent with 16 ticks/us.

[Per-frame initialization](https://github.com/14vvp93/mt8163_canbus/actions/runs/50920434380) locates actual LCD object constructor at 0x42003e10, which calls frame init 0x420082c0 for offsets +8,+48,+88 (290/291/28F). Frame init at 0x420082dc explicitly clears +0x20 and +0x24. LCD reset and mapper reviewed do not set a nonzero transmit period; no matching early direct halfword writes to these members were found. Thus the archived LCD path has no evidenced fixed per-frame delay; it attempts registered frames on each app loop (caller 0x420031c8..0x4200321e) subject to bus/queue availability and other work. Exact wire period cannot be derived from this alone. This is static evidence for v4.0.0.63 only; no hardware trace, no Raise timing changes, no new firmware image. Future verify any other writes/indirect configuration and loop scheduling if a precise measured cadence is required. Do not copy zero period into Raise unbounded sender.
