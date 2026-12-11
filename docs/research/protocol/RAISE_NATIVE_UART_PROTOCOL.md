# Native UART protocol — draft v1

Independent CANBOX firmware and Android serial owner. Not the stock FC/FD protocol.
19200 baud, 8N1, theoretical 1920 bytes/s per direction.

## Frame
COBS encoding of the following raw bytes, followed by zero delimiter.
All multibyte integers little endian.
- version: u8 = 1
- type: u8
- sequence: u16, per direction, wraps modulo 65536
- payload length: u8, 0..48
- payload
- CRC16: u16, CCITT-FALSE (poly 0x1021, init 0xffff, no reflection, xorout 0)
CRC covers header and payload. Check vector "123456789" = 0x29b1.
Maximum raw 55 bytes, encoded including delimiter 57 bytes.
Receiver rejects malformed COBS, length, CRC and unsupported version; discard oversized input until delimiter. No allocation.

## Candidate message types
0x01 HELLO request: empty.
0x02 HELLO response: capability bitmap u32, uptime_ms u32.
0x10 CAN sample: tick_ms u32, standard ID u16, DLC u8, DLC data bytes.
0x11 diagnostics: uptime_ms u32, CAN queue drops u32, UART RX drops u32, telemetry drops u32.
No CAN TX, display or INFO command in v1 passive bring-up.
No arbitrary CAN injection.

## Scheduling
Host initiates HELLO. No telemetry before successful negotiation.
Send latest changed supported CAN samples, coalescing by ID; periodic refresh required even when unchanged. Receiver tracks freshness independently of link liveness.
Initial candidate cap: 50 samples/s, 22 bytes maximum per sample on wire (1100 bytes/s), plus diagnostics at 1 Hz. No unbounded backlog.
Preserve acquisition timestamp; modulo arithmetic for tick wrap. Reset host state on new handshake.
Frame enqueue must be all-or-nothing under UART IRQ ownership. Sequence gaps are diagnostic, not retransmission requests.
Exact refresh and stale limits require vehicle captures. Capability bits and session restart handling require further specification.
No production Android changes or physical flashing. Draft requires review and host/firmware codec tests.
