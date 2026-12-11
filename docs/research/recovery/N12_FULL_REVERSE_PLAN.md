# Full firmware reverse-engineering work plan

User priority: analyze the whole original Raise N12 application before extending speculative models. Original Mazda UPG SHA256 263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074, archive FW_DUMP job 145308428072. This pass reconstructed all original bytes and independently recomputed the SHA256 with a JS implementation (empty-string test and exact reference match). Decoded using popcount/permutation; decompressed 1524 initialized RAM bytes, consuming 433 compressed bytes. No hardware or installation images.

## Work packages and exit criteria

| Package | Scope | Exit criteria |
|---|---|---|
| 1 | Global image map, seeds, control-flow candidates, data regions | Reproducible inventory with source digest; classify unresolved indirects and ambiguous bytes explicitly |
| 2 | LCD and temperature including negative/zero, INFO, auxiliary SPI | Trace all reachable writers/readers and output destinations, differentiate stock behavior from proposed models |
| 3 | CAN receive and all 15 dispatch handlers, steering input and status | Annotated handlers, state fields, dependencies and output cross-references; unknowns marked |
| 4 | UART receive/transmit and 12 command handlers, timers and queues | Complete dispatch and mode/command routing; bounded I/O analysis |
| 5 | MCU/peripheral setup, IRQs, GPIO, ADC, SPI, timing | Register-map and pin evidence, platform-specific uncertainty separated |
| 6 | Reset, scatter, persistent Flash, updater/recovery | Application-side write/boot transition map; actual absent loader and recovery remain device prerequisites |

Packages overlap semantically; the byte bins below partition the entire file and do not assert exact function boundaries. Maintain an evidence ledger of verified instructions, candidate references, data and unresolved control transfers. A completed work package needs a semantic review, not simply byte coverage. No new speculative rendering or Android implementation during the full-map pass.

## Package 1 initial results

Generated `N12_IMAGE_INVENTORY.json` using the same inventory function committed as tools/reverse/inventory_image.mjs. All addresses in the JSON are decimal FILE offsets unless value/flashBase/stack/scatter physical addresses. Re-run against original .upg or archived .log; SHA256 gate rejects other images. The recursive walk starts at vector entries, CAN/UART dispatch pointers and scatter initialization callbacks; detects instruction widths, immediate branch forms, basic return/indirect forms and literal LDR references. No LLVM full disassembly executed in this turn; this is a conservative pattern walker, not a complete Thumb decoder. Reachability can be wrong after unrecognized PC writes or invalid opcodes. Linear BL/B.W candidates kept separately, including data false positives. No function count claimed.

- 0x80..0x1C7 vector region: 82 words including initial SP; 21 distinct handler targets.
- 15 CAN and 12 UART entries; 50 distinct vector/dispatch/scatter entry seeds.
- 3618 candidate instruction starts, 8728 visited bytes, 56 distinct direct BL target candidates; 3 unresolved indirect sites, 0 instruction-overlap conflicts.
- 488 linear immediate BL/B.W candidates, 154 starts also visited. These are not verified instructions or completeness metrics.

| File offset range (exclusive end) | Work bin | Bytes | Walked | Literal referenced | Unclassified* |
|---|---|---:|---:|---:|---:|
| 0000–0080 | container | 128 | 0 | 0 | 0 |
| 0080–01c8 | vectors | 328 | 0 | 0 | 0 |
| 01c8–0800 | startup-and-queues | 1592 | 636 | 12 | 944 |
| 0800–12ac | runtime-uart | 2732 | 910 | 100 | 1722 |
| 12ac–1880 | display-a | 1492 | 36 | 0 | 1456 |
| 1880–1900 | identity-data | 128 | 0 | 0 | 0 |
| 1900–1e60 | display-b | 1376 | 0 | 0 | 1376 |
| 1e60–2e0c | can-and-queues | 4012 | 3366 | 144 | 502 |
| 2e0c–3634 | uart-handlers | 2088 | 2022 | 56 | 10 |
| 3634–41a4 | storage-peripheral | 2928 | 1044 | 56 | 1828 |
| 41a4–4e90 | drivers-timers | 3308 | 656 | 60 | 2592 |
| 4e90–53c8 | scheduler-service | 1336 | 58 | 4 | 1274 |
| 53c8–53e8 | scatter | 32 | 0 | 0 | 0 |
| 53e8–559c | compressed-ram | 436 | 0 | 0 | 0 |

*For code-candidate bins only; other bins are separately classified by existing format evidence. Literal and visited sets may overlap, flagged in JSON. Unclassified is not free flash.

Initial RAM rechecked: A[1] at 200003FD = 00, INFO gate 200003CF = 00, mode 200000EC = 00, aux at 20000008 = 0C 06 02. Initial value is not qualification of live state. A1 seed no longer unknown for cold startup; do not automatically reseed after runtime loss. The 0x433 value C2 and speculative signed renderer remain separate. Package 2 must review display callers and all state writers, especially 0x1390/0x1570/0x1518, 0x1900 and CAN vs SPI destination before claiming stock negative-temperature support.

## Next

Resolve startup literal/indirect flow, table branches and unclassified bins using real instruction disassembly, then semantic packages in order. Inventory is a starting point, not completion. Actual loader bytes are not included in this application image; no inference that full loader reverse is possible from UPG alone.

## Package 1 follow-up: reviewed startup and switch edges

Fresh archive reconstruction (21916 bytes; original SHA gate remains in reproduction script). Local LLVM Thumb disassembly executed on excerpts of startup, UART state switch and main loop. Exact halfword checks against original offsets used to guard the annotations; previous local pasted startup excerpt was two bytes short in the default handler region, so all addresses below use exact indexed source bytes, not the shifted listing.

- Reset vector 1DC loads 08006FA5 at 1F8 and BLX at 1DE -> 4824 (system initialization), then loads 08002949 at 1FC and BX at 1E2 -> 1C8. 1C8 loads SP=200026A8, BL 264. 264 loads scatter table boundaries 08007B48 and 08007B68, then iterates 16-byte records; 274 BLX r3 calls the two initialization callbacks (0x288 and 0x4E80, as decoded from the table). 27C BL 1D0, which loads 08007ABD from 1D4 and BX at 1D2 -> 533C.
- 533C main masks interrupts, countdown loop, calls 3B7E at 5348 and 4FE4 at 534C, enables interrupts, invokes 4EE4 at 5352 in a loop. This also corrects an older 3D20 startup-call annotation.
- UART state machine at CF0 uses CMP r0,#8; BHS D9C; TBB [PC,r0] at D10. Eight bytes D14..D1B are 44 07 44 44 0E 17 1F 34, corresponding to targets D9C,D22,D9C,D9C,D30,D42,D52,D7C. State1 has separate call 52FC before returning to switch. These are real table entries, not instructions.
- New data exclusions: startup literal pools, switch bytes and 5358..53C7 trailing constant/identity pool. Exact data/code boundary remains subject to review. Original-only annotations require exact opcode matches; generic synthetic walker remains annotation-free.

New map: 7769 candidate instructions, 19120 visited bytes, 160 direct BL target candidates, 4 remaining indirect candidates, 0 instruction overlap conflicts. Previous initial inventory metrics above are historical. The remaining indirect transfers and unrecognized PC writes still require review. Do not call these coverage values semantic completeness. No application changes, no flashable image.

## Package 1/2 follow-up

[Indirect key route and display audit](N12_INDIRECT_KEY_DISPLAY.md) resolves the previously missing table-driven route to 47B4 through 3D64/3DB8. CAN/UART dispatch targets already seeded. Countdown callback still needs independent verification. Display direct callers and separate numeric path 1900 identified. Do not assume MODE/PREV/NEXT CAN source; ADC-oriented route is now the leading evidence. No speculative implementation changes.

[ADC classifier and key state machine](N12_ADC_KEY_STATE.md) supersedes earlier key table numbering. Continue numeric LCD semantic package, then independently confirm per-channel ADC state restore and physical mapping.

[Numeric display source closure](../display/N12_NUMERIC_SOURCE_CLOSURE.md): all five direct 1900 page inputs originate from UART85/CAN400; no direct signed AMB renderer here. Continue CAN LCD record writers before claiming physical LCD behavior.

[CAN LCD templates and writer boundary](../display/N12_CAN_LCD_TEMPLATES.md): cold records recovered; direct literal writers are host text/control and scheduler paths. Review derived pointers, TX ABI and physical routing before claiming closure.

## Strategy reaffirmed

User approved complete original reverse in large packages before implementing further functionality. Full analysis #6 and regression #30 passed. See [protocol audit package](N12_PROTOCOL_AUDIT_PACKAGE.md) for the next combined CAN/UART semantic review. Existing candidate firmware remains untouched. All workflow failures must be examined and fixed before advancing.
