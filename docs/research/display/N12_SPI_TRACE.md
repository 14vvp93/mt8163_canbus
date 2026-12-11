# N12 SPI selector and logical GPIO trace

Freshly decoded archived FW_DUMP job 145308428072 with the recovered per-block bit permutation; local clang ARMv7-M assembly and llvm-objdump disassembly of 1D00..1D7F and 4180..42BF. Also decoded 1CC0..1CFF: suffix at 1CF8 is LDR r2,[pc,#0x74] (literal 1D70=20000008), PUSH {r3,lr}, LDR r0,[r2,#8], ADDS r0,#1. At 1D00 stores counter. 1D28..1D34 resets it when >10. This supersedes the unresolved selector-1 note in N12_SPI_MODEL.md.

Selector 1 at 1D36..1D54 passes first=0, second=3, command=49, data pointer=20000008, length=3. Selectors 2..10 unchanged. The next invocation resets counter to zero with no transfer. Actual cadence/caller and auxiliary three-byte semantics are not established. The caller must provide qualified auxiliary bytes; missing auxiliary data resets the proposed scheduler without output. Counter is invocation-based, not milliseconds.

Logical transport 41A4..429E for supported packets:
- call 187C mask 40; first selector 0 calls 187C mask 10, then 187C mask 04; first selector 2 instead calls 3D16 mask 10 before 187C mask 04.
- delay 20; exchange command; delay 40; 3D16 mask 40; delay 40.
- second selector 3 calls 187C mask 10 and 04; selector 4 calls 187C mask 10 and 3D16 mask 04.
- each payload byte: 187C mask 40, exchange byte, delay 20, 3D16 mask 40, delay 40.
- delay 60; 3D16 masks 10,04,40.

Masks and delay counts above are hexadecimal GPIO masks and decimal raw delay arguments. This trace is pure data, not physical GPIO set/reset levels, microseconds or a driver binding. n12_spi_trace produces at most 84 events; existing bounded transfer callbacks remain abstract. No target writes or traffic. New packet length is 4 or 15. Tests cover 1000 complete scheduler cycles, qualification loss, and exact logical phase sequence for all four packet types. Full regression pending at commit.
