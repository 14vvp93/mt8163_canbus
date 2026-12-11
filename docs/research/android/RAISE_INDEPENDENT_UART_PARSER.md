# Independent Raise UART receive parser

Reopened actual decompiled PacketManager.java, methods unpackHead_FD_Standard (line 286) and unpackHead_FD_AND_FC (line 602), from research/raise-mzd05. Existing firmware transmit framing and 64-byte TX consumer bound from RAISE_UART_TX_PROFILES.md and RAISE_UART_QUEUE_CAPACITY.md. Implementation is a new standalone host-side JS model, not a copy of AutoCAN Java.

Profiles:
- standard: FD, length, command, payload, additive checksum excluding header. Length = payload length + 3, total = length + 1.
- mixed: same variable-length framing with FC; fixed FD comprises header, four data bytes and additive checksum.
- Explicit profile selection, no ambiguous automatic detection. Returns fixed frames without inventing a command ID.

The 64-byte bound is a conservative design decision based on the analyzed Raise TX consumer; not a claim about the maximum of every vendor protocol. The parser accepts length 3 (empty payload) as a valid mathematical frame; this is not a claim of compatibility with the stock AutoCAN state machine, whose decompiled transition appears unable to complete such a short frame. Unknown commands are returned as raw typed frames, not interpreted as vehicle signals.

## Executed verification

Commit ca0cdb0, firmware/raise_uart_host_parser.mjs. 28681 assertions passed on original implementation and again after reading the committed source from GitHub. Synthetic fixtures cover both profiles, all payload lengths 0..60, every two-chunk split, consecutive packets, noise, invalid lengths/checksum, reset after truncated frame, embedded header bytes, fixed FD split positions, profile isolation and 20000 single-byte noise inputs with bounded-buffer assertions.

## Limitations and next steps

No actual UART access, no command transmission, no Android APK or firmware modification. A plausible corrupted length can delay recovery until enough bytes arrive or the caller resets the parser after a gap; additive checksums cannot guarantee detection of all corruption or prevent all false resynchronization. Reset must be driven by a validated transport/lifecycle policy. No real packet fixtures available in this pass. Installed model profile and access permissions remain unknown. Next: build typed read-only decoder for verified stock door/trip/ambient fields with independent validity and length checks; validate using real captured packets before claiming parity. Do not remove AutoCAN or open ttyS2 concurrently.
