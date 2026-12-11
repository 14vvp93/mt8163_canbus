# N12 peripheral initialization boundary

Offline design, 2026-12-07. Candidate N32G43x/L43x register map, not an identified MCU. Sources: RAISE_N32_DFP_AUDIT.md, RAISE_N32_UART_DRIVER.md, RAISE_CLOCK_CAN_TIMING_VERIFIED.md, RAISE_CAN_RX_DRIVER.md.

| Peripheral | Corroborated offsets | Outstanding write semantics |
|---|---|---|
| CAN | base 40006400, MCTRL +0, MSTS +4, RX mailbox +1B0..1BC | FIFO release +0C bit5, W1C flags, silent bit31, init/sleep acknowledgments require exact SDK field audit |
| USART1 | base 40013800, STS +0, BRR +8, CTRL0 +C | status/data read order, error clearing, TXE interrupt gating |
| TIM4 | base 40000800, STS +10, PSC +28, ARR +2C | UIF W0C mask and update generation |
| GPIOA | base 40010800, PMODE +0, POTYPE +4, PUPD +C, AFH +24, DS +2C, SR +30 | exact pin mux and electrical behavior |

Initialization must be split into board qualification, clock/reset, passive CAN setup, UART/timer setup, and IRQ activation. No GPIO writes before board qualification; no CAN TX mailbox writes. On CAN handshake timeout leave the peripheral isolated and do not enable IRQs or configure TX pin. Clock readiness must be checked before deriving BRR/BTR/PSC; no silent fallback to incorrect rates.

Runtime audit: existing mock assumes FIFO release and timer W0C semantics rather than independently proving them. TXE interrupt must be disabled when TX queue empty and rearmed without a lost wakeup; current step function does not implement IRQ gating. Drop counters need an ownership/snapshot contract before foreground reads. Host stress tests are sequential, not concurrent ISR proof.

Next: retrieve exact candidate SDK definitions and compare field-level behavior, then implement bounded initialization against injected N12Bus and tests for timeout, register preservation and silent-only operation. No executable startup or real MMIO added here.
