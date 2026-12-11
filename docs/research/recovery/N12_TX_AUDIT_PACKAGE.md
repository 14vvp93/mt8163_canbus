# Outgoing UART/CAN audit package

Regression #32 (48881100330) passed for the previous documentation commit. Full #7 (48877264232) remains last full-analysis success. Existing confirmed outgoing paths include UART32/33 len6 from CAN445 change-detection, UART12 len1 from key callback, UART31 len6 identity reply, UART69 len20 identity path, and UART9A len9 ADC diagnostic path. These are examples, not a complete message inventory.

New full-image report enumerates direct BL and B targets for UART TX DFC, CAN builder 05B8 and queue 245C from decoded candidate starts, keeps direct and tail contexts separate, and records the preceding candidate instruction window. Asserts known UART sites 2966,29E8,4804. Also exports literal-load reference values and logs CAN/UART handler literal bases, plus dispatcher/parser/periodic service excerpts. This is read-only static analysis; argument tuples can be transient abstract states, not verified dynamic packets. No new runtime code.

Next semantic pass must distinguish fixed and variable lengths, exact change detection and periodic gating, and confirm caller input ABI. Do not infer physical quantities from numeric message types alone. 
