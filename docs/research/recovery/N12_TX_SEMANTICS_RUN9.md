# Run 9 TX semantic evidence

Full #9 (48884886183), regression #34 (48884886166) success. Artifact 16573897542. 7837 decoded candidates, 1371 RAM references, 84 CAN LCD references, 533 contexts, 300 unknown-only sites. All retained callback assertions passed. Exact TX observations archived in N12_TX_RUN9.json (39 sites).

## UART framing at DFC

Arguments r0 type, r1 data, r2 length n. Selector loaded at DFE from literal ED4 = 20000504. Mode1 builds [2E,type,n,data...,~sum(type+n+data)&FF] (E0E..E1C, EB6..ECE). Mode2 tests flag at E1E, literal EDC = 200003b6. If nonzero tail calls EE0: [FD,n+3,type,data...,sum(n+3+type+data)&FF]. Otherwise type28 special case [FD,data...,sum(data)&FF] with n+2 output bytes; types 11/12/32/40/7D/24/41/33/29 use FC header, n+3 length, type and additive checksum. Other types also fall through to FC construction at E80 but without executing E7E MOV FD replacement: initial R6=FD, so use FD header instead. Mode values other than 1/2 return without sending. No physical mode assignment claimed. Checksum excludes header. No explicit payload bounds check in DFC; byte loop counters and length truncation matter. Queue capacity and caller constraints still need audit. 

CAN builder 05B8 selects standard when ID<800h, extended otherwise, stores DLC at +8, IDE at +9, RTR zero +A, payload +B; queues via 245C. No DLC validation in builder itself. Dispatch 052C passes payload pointer and length; UART CB0 passes pointer+2 and adjusted length. This does not prove each handler independently validates minimum length. 

Change-detection helper 1248 returns1 on first differing byte else0. Copy helper1266 copies source to destination. UART31/40/41 service 11AC compares buffers and sends on change, 41 additionally gated. UART29 via10D4 similarly compare/copy. 1066..10C2 periodic path requires mode bit7 clear, state +16 zero, +1C nonzero, +11 zero; counter +F increments while below20 and even values queue CAN record, second counter +12 sends UART40 after >5; UART32/33 additionally gated by +2. Exact elapsed intervals need caller timing review. 

## Next package
Hardware map and initialization audit: group exact resolved MMIO addresses by 1KiB block, export all 82 vector words, review startup/clock/ADC/SPI/Flash and RX parser excerpts. No exact MCU identification yet. No runtime code or installation image.
