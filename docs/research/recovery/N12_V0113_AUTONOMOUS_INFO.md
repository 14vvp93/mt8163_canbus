# Autonomous BK INFO

Requirement: steering MODE long toggles INFO mode, NEXT short advances, PREV long resets. Must operate with head unit disconnected, provided Raise has power and valid vehicle CAN. No UART negotiation or keepalive dependency. Telemetry session remains separate.

Pinned V0113 CI 50638256331 confirms periodic selector loads 0x200004B4 from literal 0x08007658; counter 8 selects minus 20 (0x200004A0, stock 28F template) and branches to BL at 0x08007636 targeting 0x08004BDC. Other three templates share this call. Overlay must pass non-28F unchanged, never mutate stock template, and never add a transmission. Enqueue ABI and timing still require qualification. Activation remains blocked; hardware behavior not verified.
