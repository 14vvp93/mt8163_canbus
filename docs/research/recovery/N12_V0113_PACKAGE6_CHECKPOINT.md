# V0113 package 6 integration checkpoint

Autonomous key lifecycle separated from UART telemetry session. Periodic TX call 0x08007636 redirects to a single-enqueue adapter targeting stock 0x08004BDC. Candidate overlay uses a local copy only for the stock 28F template. Hardware qualification flag remains zero: no autonomous activation or modified CAN traffic. MODE/NEXT/PREV gesture mapping unchanged. Remaining: qualify ADC route and CAN freshness, pulse duration against successful enqueue and actual TX, stock short MODE semantics, host INFO overlap, signal mapping and physical recovery. No flashable release.

## UART trial contract

Host to Raise: candidate seven-byte dispatcher record [07 B0 42 4B 01 action checksum], action 1 START, 2 KEEPALIVE, 3 STOP; checksum is sum of preceding six bytes modulo 256. Mode 2 only. Physical dispatcher framing and MCU forwarding remain unverified. RX bridge observes only and always forwards to stock; it does not execute physical commands.

Raise to host: candidate FC 10 B1 42 4B 01 slot/fresh sequence payload[8] checksum; checksum covers bytes 1..15. Nine slots: 201,420,265,433,285,400,460,2A0,295. Fresh flag bit 7; stale payload zero; sequence modulo 256. Maximum five packets per second, stock queue priority. Host must invalidate its cache on disconnect or timeout; no arbitrary CAN TX command is allocated.

Session timeout 3000 nominal ticks; autonomous INFO independent of session, but hardware qualification disabled. CI 50641934055 passed single-byte corruption cases (1785), start/keepalive/stop and timeout. CI 50641518195 and 50641518130 passed regression and public replay. These are software tests, not hardware proof.

Remaining gates: exact RX framing, MCU passthrough in both directions, TX command collision audit, independent physical signal calibration (especially 43E body, trunk, ambient and climate), INFO timing measured from actual transmission, SRAM/stack and recovery. No release approval.
