# V0113 integration trial

CI: https://github.com/14vvp93/mt8163_canbus/actions/runs/50630140886

Baseline commit: 322de64fb99bf9a41099a5953b10c2f148f72555.

The in-memory 128 KiB patch simulation passed. Allocated Flash sections: 0x08008000 (3924 bytes), 0x08008F54 (16 bytes). BSS: 188 bytes. Changed bytes: 3907. Simulated SHA-256: `7dc8bf4b97e8ff02442159dd5acf5ea535d0a1f343fefc81d170a826aca8e5e1`.

Five candidate hooks: CAN 0x08002D26, timer 0x0800705C, startup 0x08007AC8, foreground 0x08007720, UART RX 0x08003572. Loader and all bytes outside permitted patch ranges are preserved. RX bridge remains passive; physical commands cannot start a session. B0/B1 and control frame layout remain provisional. No BIN or UPG exported.

## Remaining gates

- Qualify physical RAM ownership, stack headroom and timing.
- Verify UART framing, queue ABI and mode changes; test command execution and stock pass-through.
- Verify MCU transport and Mazda signal mappings with captures.
- Preserve stock handlers until replacements are validated; subsequently eliminate duplicate processing selectively.
- Verify recovery and loader acceptance before deployment.

Package 5 offline integration milestone passed; deployment remains blocked. Package 6 can proceed with host-side functionality tests independently of physical qualification.
