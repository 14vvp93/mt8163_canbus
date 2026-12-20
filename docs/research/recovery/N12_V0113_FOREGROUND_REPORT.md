# V0113 package 3: foreground integration boundary

Baseline 8174b9a: [offline CI passed](https://github.com/14vvp93/mt8163_canbus/actions/runs/50621924236). Source remains non-flashable.

## Startup and scheduling
The [scheduler audit](../protocol/RAISE_SCHEDULER_AND_QUEUE_AUDIT.md) identifies startup 0x533C (file offsets), initialization calls to 0x3D20 and 0x4FE4 and the main loop at 0x4EE4. The selected candidate service boundary is the unconditional original UART selector call at 0x4FA0, after CAN RX/TX and UART RX, before the stock display tail. Keep the earlier conditional 0x4F32 opportunity and original selector behavior intact. New SHA-bound audit checks these foreground direct edges and interior edge/literal overlap and emits original bytes. The startup assertion failed in the conservative walker (CI 50622525226); report linear startup branch candidates separately and retain startup reachability as unqualified. This does not install a wrapper or prove that all indirect entries are resolved.

## Queue owner
The [queue evidence](../protocol/RAISE_UART_QUEUE_CAPACITY.md) identifies the 256-byte TX ring descriptor at 0x20000CFC and backing at 0x20001008. The foreground adapter accepts a copied view, checks backing, capacity and index bounds, and permits optional reporting only when read equals write. Invalid descriptor or lost qualification stops and clears the observer; valid descriptor alone cannot restart it. Explicit start after initialized BSS and qualified clock/link remains mandatory. No hardware dereference, command allocation or new CAN transmission. The same foreground owner must verify snapshot and synchronously copy/enqueue without competing producers. Existing stock enqueue is not yet bound; the report callback models it. Stock pending frames always take priority.

The existing CI state regression now tests wrapped busy ring, empty ring, invalid index/backing/capacity, null descriptor, loss and explicit reactivation. The ARM partial link includes the adapter; build artifact contains the foreground audit. No physical assurance from mocks.

## Placement
The audit reports stock scatter and extent, not a proof of unused RAM/Flash. No fixed placement approved, no modified BIN/UPG, no changes to the V0112 recovery backup. Next close the candidate linked memory footprint, verify queue producer ownership and the actual startup/qualification handoff. Independent restoration and bench timing still required.
