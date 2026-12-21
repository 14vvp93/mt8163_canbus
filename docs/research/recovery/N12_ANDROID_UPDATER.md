# Android N12 updater — phase 1
Transport-independent Java port of tools/diagnostics/raise-update.py.
The Wire contract requires bounded reads, monotonic time, drained writes and exclusive root UART ownership. No physical UART implementation or UI is connected in this phase.
Checks: SHA-256 and expected package size, N12 identity, magic handshake, block bounds, full coverage before success. Resume is explicit only. Loader success is not flash readback.
Next: fake transport regression, root native transport with termios restoration and ownership checks, lifecycle-safe foreground service and FIRMWARE tab. Do not enable hardware writes before these checks.
