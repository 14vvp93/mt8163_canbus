# Outgoing UART/CAN audit package

Regression #32 (48881100330) passed for the previous documentation commit. Full #7 (48877264232) remains last full-analysis success. Existing confirmed outgoing paths include UART32/33 len6 from CAN445 change-detection, UART12 len1 from key callback, UART31 len6 identity reply, UART69 len20 identity path, and UART9A len9 ADC diagnostic path. These are examples, not a complete message inventory.

New full-image report enumerates direct BL and B targets for UART TX DFC, CAN builder 05B8 and queue 245C from decoded candidate starts, keeps direct and tail contexts separate, and records the preceding candidate instruction window. Asserts known UART sites 2966,29E8,4804. Also exports literal-load reference values and logs CAN/UART handler literal bases, plus dispatcher/parser/periodic service excerpts. This is read-only static analysis; argument tuples can be transient abstract states, not verified dynamic packets. No new runtime code.

Next semantic pass must distinguish fixed and variable lengths, exact change detection and periodic gating, and confirm caller input ABI. Do not infer physical quantities from numeric message types alone. 

## Run 8 failure and correction

Full #8 (48883235560, job150330055031) failed on the required UART call at 4804; regression #33 (48883235230) passed. Preserve the failing assertion. The callback 47B4 is an additional analysis seed not completely represented by the inventory edges. Direct B/CBZ/CBNZ targets now derived from Capstone immediate operands in both propagation and local protocol walks. Added assertions for 4816 write to 200004AF and 47C2 write to 200003D1. IT-block predication, arbitrary indirect branches and full alias tracking remain limitations. New results pending CI.

Partial failed-run evidence (not a complete inventory): UART TX 10A0/120A type40 len8 RAM2000044E; 10B2/29E8 type32 len6 RAM2000041E; 10C2/2966 type33 len6 RAM2000042A; 1100 type29 len2 RAM200003EC; 11E0/35A2 type31 len6 RAM20000418; 123A type41 len10 RAM20001130; 12A0 type12 len1 RAM200003CC; 4390 type12 len2 RAM200003D1; 3FA6/5278 type9A len9 RAM20000C64; 51D8 type99 len4 RAM20000030; 5282 type97 len4 RAM20000404; 52E8 type67 len4 stack; 09A4 type69 len20 stack; A20 type69 variable/unknown length. CAN builder calls to IDs489/480/49A len8, RAM20000436/43E/446 respectively. These are abstract argument observations, physical meanings and cadence still require review. Synthetic stack addresses are not actual RAM.

Run 9 and regression34 succeeded; see [TX semantic evidence](N12_TX_SEMANTICS_RUN9.md). Hardware audit next.
