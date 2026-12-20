# Package 5 — UART absolute-link trial

Initial absolute ELF passed [CI 50624982050](https://github.com/14vvp93/mt8163_canbus/actions/runs/50624982050). Trial RAM 0x20003000 and Flash 0x08008000 remain unqualified.

This increment adds an uninstalled UART adapter using descriptor 0x20000CFC, backing 0x20001008, capacity 256 and candidate stock enqueue Thumb address 0x08005505. See ../protocol/RAISE_UART_QUEUE_CAPACITY.md. Checks descriptor and empty queue again immediately before enqueue. Only synchronous foreground ownership is permitted. ABI is inferred from existing disassembly, not physically verified. No activation or negotiation source is installed. Startup initialization, concurrency proof, actual branch disassembly and memory ownership remain open. No stock patch or flashable image. Trial workflow compiles and links the adapter separately from the existing audited partial object.
