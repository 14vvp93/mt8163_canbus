# Candidate FIFO loss and UART completion

Baseline 0818605; both latest offline runs successful (48956790403 and 48956776510).

The injected runtime now samples FIFO0 status once before reading one mailbox. Candidate bxCAN FOVR0 bit 4 is acknowledged by a dedicated write-one mask, and increments the existing atomic can_dropped counter even when no mailbox is pending. FULL bit 3 alone is not loss. The foreground recovery model already treats any change in this counter as a discontinuity before retrying pending output. The counter counts observed loss episodes, not exact lost frames; simultaneous hardware/software losses may increment twice. A sticky flag cannot count multiple overruns before observation. Actual silicon W1C behavior remains unverified; see hardware/RAISE_N12_REGISTER_SEMANTICS.md and CAN_ClearFlag in the referenced N32 driver.

Added n12_uart_idle_locked: software TX ring empty AND candidate USART TC bit 6 set. TXE alone is insufficient. Caller owns TX and masks UART IRQ; this is not a host acknowledgment or physical link reset. Existing explicit recovery boundary remains required. The helper is deliberately not wired into rearm because external reset is also a valid boundary and the lifecycle contract is not yet implemented.

Mock regression covers empty FIFO overrun, repeated observation, FULL plus overrun with data, FULL alone, empty TX with TXE but no TC, pending TX despite TC, and final TC. No physical MMIO, CAN transmission or deployment. New CI pending. Next: explicit qualified lifecycle with stop/restart and injected IRQ ownership; validate candidate register semantics against identified silicon.
