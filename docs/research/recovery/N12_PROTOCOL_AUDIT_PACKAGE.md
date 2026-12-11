# Protocol semantic audit package

Full analysis #6 (48874964041) and offline #30 (48874964024) passed. Artifact 16567369836. 192 frame-local stack sites classified; 300 unknown-only sites remain versus 492 previously. Physical RAM references unchanged (1356). No claim that resolving stack addresses proves all stored values.

The next workflow exports all 27 original dispatch handlers (15 CAN, 12 UART), individual reachable instruction listings, direct calls/tail/shared links, transitive entry closure, RAM references, unresolved sites and R0-load candidates. R0-load offsets are NOT confirmed payload offsets: register reassignment and caller ABI require manual review. No automatic DLC inference. Exact local listings are also printed to logs. Shared tails and indirect transfers remain explicitly marked, not silently assigned to a function. All output is static evidence.

User-approved strategy: full original reverse first, implementation deferred. Current semantic package groups CAN/UART together; subsequent packages review LCD/ADC and MCU/startup/storage using the same evidence. No runtime changes or flashable images.

Run 7 and regression 31 passed. [Semantic review](N12_PROTOCOL_SEMANTICS_RUN7.md) and exact candidate listings retained. Further UART TX and settings audit required.
