# Source shutdown readback and bench exit gate

Baseline 26beef9, offline #108 (49009347328) passed. Lifecycle previously marked STOPPED after disable writes without checking whether owned control fields actually cleared. New independent bitmask identifies CAN RX0 interrupt enable, UART control, TIM4 interrupt enable and TIM4 run control that remain active. Finish still requires UART ring empty and TC before attempting stop; after the IRQ mask/disable/clear callbacks, read back those four fields. Failure enters FAULT/unprepared, prohibits further normal events, restart and drain; only externally confirmed reset may clear it. This is a software ownership state, not a claim that physical hardware is safe or inactive. CAN controller may continue receiving in silent mode. NVIC callbacks are void and not independently verified. Existing low-level core stop remains available; lifecycle is the checked path.

Mock regression covers all 15 nonempty combinations of ignored disable writes, diagnostic bitmask, no additional unmask, restart prohibition and external reset confirmation. Existing 10 successful restart and drain tests remain. New CI pending.

## Bench admission checklist

- [ ] Exact board and MCU revision, pin continuity and voltage independently established.
- [ ] Read-only backup repeated and validated; restoration route independently qualified.
- [ ] Physical CAN transmitter isolation verified; no inferred isolation from register state.
- [ ] Candidate clocks, vector mapping, IRQ masking/readback and register semantics checked against exact part.
- [ ] Passive instrument captures and measured timing, loss, stack and critical-section limits recorded.
- [ ] Separate authorization for any later active test, with recovery and abort criteria.

All physical entries are NOT_TESTED. See N12_BENCH_READINESS.md and N12_STARTUP_ACTIVATION.md. No actual hardware operations, no installation image. Next useful offline work: consolidate evidence and prepare a machine-readable bench record validator, without inventing measurements.
