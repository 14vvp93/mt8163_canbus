# Master review — V0113 foundations, backup and bench gates

2026-12-22. Documentation-only retrospective of 15 source documents. Read against the stock-preserving V0113 strategy and later [integration review](MASTER_REVIEW_V0113_INTEGRATION_UK.md). Historical package figures and pending gates are not current firmware build results. No new implementation, hardware test or update image.

## Source-by-source findings

| Source | Retained result and limitation |
|---|---|
| [Development package 1](N12_V0113_DEVELOPMENT.md) | Exact V0113 application 21788 bytes; relocatable observer bridge at 08002D26 -> 08002CAC, preserves input/registers and stock dispatch, 24-byte wrapper save before C call. Originally unresolved provider/dispatcher. |
| [Context package 2](N12_V0113_CONTEXT_REPORT.md) | TIM4 pending-clear edge 0800705C -> 08007138; qualified nominal tick (not guaranteed wall time), one shared context, 17-byte BK sample, 200-tick cadence, stock queue priority, transaction commits only after acceptance. |
| [Foreground package 3](N12_V0113_FOREGROUND_REPORT.md) | Unconditional foreground selector at UPG offset 4FA0; 256-byte UART TX ring descriptor 20000CFC, backing 20001008. Invalid descriptor/loss clears observer. Earlier startup reachability assertion failed; no claim of complete indirect CFG. |
| [Placement package 4](N12_V0113_PLACEMENT_REPORT.md) | ELF REL section/alignment/branch-range checks and exact reference bytes; first dry run 3320 B Flash/142 B RAM; one candidate RAM raw reference; no ownership inferred. Two memclr dependencies removed, two intentional stock symbols remained. |
| [Handoff](N12_V0113_HANDOFF_2026-12-20.md) | Historical later package 4 measurement 3368 B Flash/142 B RAM, candidate 08008000 and 20004000. 46 FF pages are not free-space proof. CI model evidence and independent V0112 recovery gate. Historical long-NEXT and PREV/NEXT mapping superseded by owner requirements. |
| [Functional package 9](N12_V0113_PACKAGE9_FUNCTIONAL.md) | Stock decoded UART RX record excludes SUM, exact six-byte control 07 B0 42 4B 01 OP; START/KEEPALIVE/STOP 1/2/3, trial only. 401 freshness 2000 ticks and CF gate, neutral marker ADC interception; 200/1500/200 tick candidate high/reset/gap. Queue acceptance is not CAN ACK or BC response. Historical active profile 5612 B Flash/232 BSS. |
| [First update object](N12_FIRST_UPDATE_OBJECT.md) | ABI 1 caller-owned passive observer, 20-byte input, 120-byte host state/74-byte snapshot; exact nine slot DLCs plus 43E DLC6..8, original record unchanged; 131072 boundary cases, 12 allowed ID/DLC combinations. |
| [First update preparation](N12_FIRST_UPDATE_PREPARATION.md) | Integrates independent 433/43E evidence, age handling even with backpressure/negotiation off, half-range wrap safeguards. Original-only UPG compare with conservative protected ranges, not exhaustive authorization. Historical local verification is not a new or approved local workflow. |
| [Observer site](N12_OBSERVER_SITE_AUDIT.md) | 15 stock handlers, table 20000574..200005EC; original consumer 32-byte frame and stock dispatch input unchanged. Passive overlap 285/2A0/400/433, 43E independently monitored. Largest uniform in-image run 17 bytes in identity data; no approved insertion range. |
| [Bench readiness](N12_BENCH_READINESS.md) | Earlier replacement-core candidate defaults and register readback fault tests; nominal 125 kbit/s CAN, 19200 UART, 1 ms tick remain conditional on actual clocks. Not a stock V0113 deployment proof. |
| [Startup activation](N12_STARTUP_ACTIVATION.md) | Candidate source-enable readback before IRQ unmask; mismatch faults and leaves IRQs masked, best-effort disable is not physical isolation. |
| [Shutdown readback](N12_SHUTDOWN_READBACK.md) | Candidate source shutdown checks four control fields; 15 failed-disable combinations exercised, fault requires external reset. No electrical safety inference. |
| [Backup validation](N12_BACKUP_VALIDATION.md) | Two matching 128 KiB reads, strict pinned V0113 application equality, region hashes and journal diagnostics; cannot establish provenance/restoration alone. |
| [Backup validator re-audit](N12_BACKUP_VALIDATOR_REAUDIT.md) | Separate acquisition consistency from exact V0113 equality; different legitimate revision may fail strict reference mode. Recommendation, not implementation. V9 failure log not inspected in source. |
| [Owner V0112 backup](N12_OWNER_V0112_BACKUP.md) | Later physical acquisition evidence supersedes earlier “dump absent” statements: two equal complete reads, ZIP CRC and 256 independently reconstructed block CRCs, RDP1 active. Loader identical across V0112/V0113 (10240 bytes); application lengths 21804/21788; original owner archive remains private. No write/restore proof. |

## Reconciled conclusions

- Preserve exact V0113 loader, stock dispatch, LCD/UART and journal; V0112 owner backup is independent recovery reference, not development base. Distinguish archived app-only UPG from full physical readback.
- Identical 15-entry CAN table IDs and 14 callback addresses across revisions, remaining 7FF callback relocated by 4 bytes. Both dispatch sites match at 08002D26; original caller differs (08007724/08007710). Static similarity is not complete semantic equivalence.
- Stock application ends at 08007D2C (V0112) and 08007D1C (V0113), exclusive; stock zero-init ends at 200026A8. Historical RAM/Flash candidates and package metrics must not be mistaken for current approved allocation.
- Preserve the current owner gesture goal: long MODE enters, NEXT advances, long PREV resets, short MODE exits, 10 s idle timeout. Historical package 9 lacked automatic idle exit and ignored short MODE inside INFO; earlier handoff had a different reset key. Do not revive either as final requirements. Physical Raise INFO/BC failure remains unresolved despite earlier trial enqueue tests; these are not proof of success.
- Distinguish observed physical readback, static disassembly, host mocks, ARM build, and actual hardware behavior. No physical restore, timing/stack/queue qualification, or loader acceptance is established by this review.
- Keep recovery source files private; no hardware or firmware changes in this batch. Prior report commit e2ac2daf passed offline regression run 51129066200.

## Audit index (15 source files, exact blob revisions)
- [N12_V0113_CONTEXT_REPORT.md](N12_V0113_CONTEXT_REPORT.md) — `c29597a7ef59c7dd37cc96dcac6dbf584f6a9c4c`
- [N12_V0113_DEVELOPMENT.md](N12_V0113_DEVELOPMENT.md) — `82b9bda041f473964137342a68ef9993086cdcb2`
- [N12_V0113_FOREGROUND_REPORT.md](N12_V0113_FOREGROUND_REPORT.md) — `5269d1291a7a0711a230f2bf469f9293fa09eb99`
- [N12_V0113_HANDOFF_2026-12-20.md](N12_V0113_HANDOFF_2026-12-20.md) — `ec99f00475d1110658defa8649275e6872bb0b65`
- [N12_V0113_PACKAGE9_FUNCTIONAL.md](N12_V0113_PACKAGE9_FUNCTIONAL.md) — `ecdb2d7f0178518b1f7a3b4bf9aa0fbe1e4ab363`
- [N12_V0113_PLACEMENT_REPORT.md](N12_V0113_PLACEMENT_REPORT.md) — `f4d0ba11ab3a626af93004d3bc3012d718bfe165`
- [N12_FIRST_UPDATE_OBJECT.md](N12_FIRST_UPDATE_OBJECT.md) — `2c6725038b141fe0925e2697e58872fc40100e36`
- [N12_FIRST_UPDATE_PREPARATION.md](N12_FIRST_UPDATE_PREPARATION.md) — `a9a60f35490eb2347a9353521d5cdcb81bbc55aa`
- [N12_OBSERVER_SITE_AUDIT.md](N12_OBSERVER_SITE_AUDIT.md) — `b954a7156f5a254fbf54817893fc794864a3133d`
- [N12_STARTUP_ACTIVATION.md](N12_STARTUP_ACTIVATION.md) — `86acaf8fb1a44beb5b0c01745ac11e49c5b95368`
- [N12_SHUTDOWN_READBACK.md](N12_SHUTDOWN_READBACK.md) — `3faa13f6a088d8260c349e89dd547304cb428524`
- [N12_BENCH_READINESS.md](N12_BENCH_READINESS.md) — `804936e5bdfb2ec0a8399ef830e890e6965331e3`
- [N12_BACKUP_VALIDATION.md](N12_BACKUP_VALIDATION.md) — `284fc24aa9bbda357b9d8565ed6613276012b94e`
- [N12_BACKUP_VALIDATOR_REAUDIT.md](N12_BACKUP_VALIDATOR_REAUDIT.md) — `9121b224b6f1e5232a88392065e870d3cc3ef2e3`
- [N12_OWNER_V0112_BACKUP.md](N12_OWNER_V0112_BACKUP.md) — `c71afb75b423f87c09144e82b50558856746e9e5`
