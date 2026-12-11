# Raise UART receive state machine

Source MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072, previously recorded SHA256 263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074. Code addresses are file offsets. Offline static analysis.

## Recovery and verification

Reconstructed blocks by enumerating the repository's 128 permutations and checking register liveness, literals, direct branches and matching return paths. New local candidate masks (decimal): 0x4C40=27, 0x4CC0=38, 0x0D00=85, 0x0D40=109, 0x0D80=84, 0x5300=54. Existing/corroborated: 0x4C80=36, 0x0C80=48, 0x0CC0=56, 0x0DC0=49, 0x52C0=30. LLVM Thumb disassembly executed locally for 0x0CF0–0x0DBF, 0x0DD0–0x0DF7, 0x0CB0–0x0CE5 and 0x52FC–0x5335. IRQ decoded from halfwords and direct branch targets. No central recovery-map changes or cryptographic claim.

## USART1 interrupt

Vector 53 (IRQ37), 0x140 mask 29 or 93, gives pointer 0x080073D1 = file 0x4C50 + Thumb bit. 0x4C50 push r4,lr; loads USART1 base from 0x4C84 = 0x40013800.
- 0x4C54 loads 0x0525, BL 0x4CDC (N32 USART_GetIntStatus pattern). If nonzero, BL 0x4DBC (read data helper), truncate to byte, BL 0x0CF0.
- 0x4C6C loads 0x0360 (USART_INT_OREF) and calls same status helper. If set, reads USART status at +0 and data at +4, matching overrun clearing sequence.
- 0x4C82 returns. No application handler called directly in this IRQ.

## RX state machine at 0x0CF0

RAM state base literal at 0x0DC0 = 0x2000004D. Input byte stored at +8; state at +6. Initialized RAM bytes at +0..+8 are [0,0,0,0,0,0,1,0,0], hence initial state 1. Buffer literal at 0x0DC4 = 0x20000DC8.

| State | Address | Action |
|---|---|---|
| 1 | 0x0D22 | Wait for FD; on match set state 4 |
| 4 | 0x0D30 | Save length minus 3 at +3; append length byte; set state 5 |
| 5 | 0x0D42 | Store command at +4 and append command; set state 6 |
| 6 | 0x0D52 | Append payload byte; when count equals (payload length + 2), sum all buffered bytes modulo 256; set state 7 |
| 7 | 0x0D7C | Compare incoming checksum with sum at +7; enqueue only if equal; reset state and fields |

Count is at +5. Sum includes length, command and payload, excludes FD header. State 7 calls 0x2D04 with queue 0x20000CF0, buffer 0x20000DC8, count bytes. Bad checksum skips queue insertion; both paths clear length, command, checksum and count and return to state 1. Other states/out-of-range values go to 0x0D9C, which increments a saturating counter and decreases another counter; semantic meaning unverified.

This confirms Android FD standard framing independently of AutoCAN: FD LEN CMD DATA... SUM, LEN = payload length + 3, SUM = (LEN + CMD + sum(DATA)) & 0xFF. The ordinary positive-payload path is now contiguous. A zero-payload LEN=3 does not transition directly from state 5 to checksum in the recovered code; state 6 consumes a byte first. Do not assume zero-payload support. No explicit length bound check seen in states 4–6; actual buffer capacity and any external guards not established. No malformed inputs sent.

## Queue consumer and dispatch

0x0DD0 checks queue 0x20000CF0 via 0x2D6A; when predicate returns zero, calls 0x2D7A with output size pointer at queue+0x18 and output data pointer at queue+0x19. Tail call 0x0CB0 passes dequeued data and size.
0x0CB0 loads protocol selector 0x20000504 and dispatch table 0x2000050C; subtracts 2 from size. Selector 1 compares table ID with record byte 0; other selectors compare byte 1. Default initialized selector is 2. On match, calls handler with pointer record+2 and payload length. Unmatched ID returns without handler. This links ordinary FD packets to the existing 12-entry table, independently of Android code.

## Additional idle-path recognizer

At state 1, 0x0D1C invokes 0x52FC before ordinary header processing. Recovered helper recognizes a four-byte sequence using state at RAM 0x2000004F and branches to 0x0F58 on completion. Otherwise it resets its progress on mismatches. This is a separate raw-byte path, not a normal FD command. Its destination and purpose are unverified; do not send it to an adapter. Next inspect the callee and surrounding state changes.

## Limits

No live UART/CAN traffic, firmware flashing or modifications. Exact behavior of alternate protocol selector 1, transmit framing, queue capacity/overflow handling, parser timeout/reset behavior and special idle-path destination still require investigation. This documents the existing implementation; no changes to the offline emulator or MT8163 Tools.
