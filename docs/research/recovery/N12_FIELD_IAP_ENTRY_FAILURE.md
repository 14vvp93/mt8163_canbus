# Physical IAP entry failure, 2026-12-21

Owner logs 14:07:14–14:08:03: ttyS2 opened true at 19200; periodic FC 0B 40 packets every six seconds; USB path /storage/udisk1/raise/V0113-BK-BENCH.upg found; EnterUpdateMode reports 27484 bytes. Start at 14:07:35.600, repeated 2E D9 start frames from 14:07:36.602, MESSAGE_INTI_TIMEOUT times = 40 at 14:07:52.623. No observed 69 handshake or block transfer; stock FC traffic continues. No evidence of erase/write. Earlier null serial object was associated with Activity onPause finish; not the blocker in this run. revACK coincides with FC traffic and is not evidence of IAP acceptance.

## Source cross-check

N12_PROTOCOL_LISTING_RUN7.txt: V0113 file offsets 35F0..3622 implement D9 selector 1 with four-byte guard, branch 361A to reset helper 0F58; selectors 6/7 return version responses. RAISE_UART_RX_STATE_MACHINE.md: ordinary application parser waits for FD, additive checksum, dispatcher selector 2. Separate raw idle recognizer at 52FC is not yet reconciled with the host frame. Current AutoCanUpgrade uses 2E and complemented checksum for version and entry commands. Thus ordinary application framing differs from host IAP framing, consistent with field timeout. Not proof that the separate recognizer cannot accept host frames. V0112 exact app handler/parser comparison remains necessary; owner backup is private and not in repo. Owner loader equality to pinned V0113 reference is already established in N12_OWNER_V0112_BACKUP.md; reference IAP config 38400. Actual baud transition remains unobserved.

## Next gate

Read-only audit of idle recognizer, V0112 app exact bytes and version response framing; verify candidate SHA (reported 27484 bytes is not a hash). Consider separate host entry/handoff implementation only after audit, without production MT8163 Tools changes. No live reset command, baud mutation, erase or repeated update requested. No new binary tests run in this documentation pass.

## Follow-up: exact guard and remaining qualification

The archived V0113 instruction listing at 3602..361A checks payload bytes 1..4 against 5E,6A,EA,87 after selector 1 at 35F0. Thus the host's payload is consistent with the application handler, but the ordinary receive envelope is not. The stock UART model documents mode 1 TX as 2E/complement and mode 2 TX as FD/FC/additive; initialized mode is 2. This is TX evidence only. The independent idle recognizer at 52FC must be checked against the complete host byte sequence before declaring the envelope mismatch causal. Existing recovery.mjs has a prior mask for 52C0 but no prior entries for 5300/5340; use the independently decoded reference app and SHA-gated disassembly rather than treating incomplete prior masks as proof. No new binary test or physical operation in this follow-up.
