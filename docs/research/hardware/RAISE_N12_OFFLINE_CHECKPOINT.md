# N12 offline checkpoint — 2026-12-07

Strategy revision 2 remains authoritative. GitHub Actions API confirms completed/success for HAL run 47801290020 (262416 cases per prior report), runtime run 47801600328 (commit 9bbfd64), and BK UART run 47773405792 (commit f043372). Job logs were not inspected in this checkpoint; runtime case count is not independently confirmed. Research index run 47812008854 failed; subsequent run 47812016904 succeeded. No firmware test failure identified in these selected runs.

Candidate N32G435 vendor English datasheet V2.1.0 memory map agrees with stock GPIOA 0x40010800, CAN 0x40006400, USART1 0x40013800, TIM4 0x40000800 and SPI1 0x40013000. Source: https://www.nsingtech.com/uploads/Microcontrollers/N32G435xx_V2.5.0/2-Datasheet/EN_DS_N32G435_Series_Datasheet_V2.1.0.pdf . This is family-level evidence, not silicon identification. Exact register access semantics, candidate SDK/SVD cross-check and mock MMIO initialization remain pending. Do not enable physical TX or drive unknown pins. No deployment, flash, or production Android changes.

Next: audit FIFO release, timer status clearing, UART error clearing and GPIO alternate function fields against candidate SDK and SVD before implementing bounded initialization. Preserve the recovery gate.
