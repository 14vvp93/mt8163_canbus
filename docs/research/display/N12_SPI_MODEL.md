# N12 SPI packet and bounded transport model

Based on [RAISE_SEGMENT_TRANSPORT](RAISE_SEGMENT_TRANSPORT.md), [RAISE_DISPLAY_SPI](RAISE_DISPLAY_SPI.md) and [RAISE_SPI_INITIALIZATION](RAISE_SPI_INITIALIZATION.md). This batch implements existing evidence, not a new physical measurement.

| Stock selector | First/second GPIO selectors | Command | Source (14 bytes) |
| --- | --- | --- | --- |
| 2,5,8 | 0,4 | 80 | 2000113A (text) |
| 3,6,9 | 0,4 | 90 | 20001156 (indicators) |
| 4,7,10 | 2,4 | 00 | 20001148 (segments) |

n12_spi_packet copies an immutable 15-byte command+payload packet from an explicitly qualified LCD snapshot. Selector 1 and values outside 2..10 are rejected without modifying output. No scheduler period, selector-1 behaviour or physical pin state is invented.

n12_spi_exchange follows stock TXE (mask 2), write, RXNE (mask 1), read. Unlike stock, each polling stage is limited by a caller-supplied poll count, not elapsed milliseconds. Stale RXNE before writing fails closed. Timeout/stale RX/phase failure latches a fault; caller must recover and requalify hardware before resetting the state. No automatic retry or automatic error-register clearing.

n12_spi_transfer uses abstract prepare/before/after/finish callbacks for framing, with finish invoked once after any prepare attempt. They are not an implementation of the stock GPIO level/delay sequence. The caller must provide bounded callbacks, serialize access, validate qualification for the entire transaction, and supply qualified hardware and timing. No real MMIO or wiring, no physical transfer, no CAN TX.

Tests: all 256 selector values; nine complete transactions; delayed readiness at exact budget; 90 injected failure scenarios (six kinds x fifteen indices, prepare failure repeats intentionally); no subsequent transfer after fault, invalid input and qualification guards. Cortex-M4 compile wrapper included. Physical destination, GPIO roles, selector-1 operation, scheduling cadence, SCK and actual delay units remain unresolved.
