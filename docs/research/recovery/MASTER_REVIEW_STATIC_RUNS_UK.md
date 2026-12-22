# Статичний аудит — 11 документів
- N12_CONSOLIDATED_AUDIT: run48904234964, reset marker61 at0801F800, journal overlap; 27 RX/39 TX sites, no loader in historical source.
- N12_CONSOLIDATED_RUN12: run48909725453,19272/20720 candidate bytes93.01%,212 seeds7837 starts50 shared300 unknown-only9 indirect. CF0 parser FD LEN-3, additive checksum, no proven append bounds. ADC midpoint and idle3422/3803.
- N12_CROSS_IMAGE_EXTENT: Mazda21788 vs VW95868 app bytes base08002800, same reset vector0800295D, SP200026A8 vs200030D8. 63/82 vector words match; not shared loader proof. Foreign image not transferable. 46 candidate pages not allocation.
- N12_FULL_ANALYSIS_RUN2: run48864178385,39 callbacks,7789 candidates; C2 producer283A readers149E/25C8, CD producer283E no resolved reader; automatic47B4 false negative.
- N12_FULL_ANALYSIS_RUN3: run48867071583,1033 RAM199 peripheral17 system contexts,47B4 write4816, UART83 CAN489/480/49A DLC8 settings not LCD.
- N12_FULL_ANALYSIS_RUN4: run48868804485,508 contexts1356 RAM427 peripheral492 unknown-only; aux read425E no writer; timer one slot not256.
- N12_FULL_ANALYSIS_RUN5: run48871302457,532 contexts490 calls; ADC phase countdown5/10/100/10, marker1 then2, changed key releases previous; nominal10ms sample.
- N12_PROTOCOL_AUDIT_PACKAGE: run48874964041,192 stack sites classified,300 unknown-only,27 dispatch handlers; R0 loads not automatically payload offsets.
- N12_PROTOCOL_SEMANTICS_RUN7: run48877264232,445 UART33/32 six-byte change records duplicate middle fields F(0)=FF else x-1; 482/48B settings masks physical labels unknown;43E D4 bits4/5/2/3->7/6/5/4, bit3 D4.0 OR D5.7, bit2 D4.1. 401 D3.1->status6 plus presence. 85 independent hour/min validation, E0/7FF no-op.
- N12_TX_AUDIT_PACKAGE: run8 failed missing4804, corrected branch traversal, run9 succeeded. Preserve failed evidence, not hardware fault.
- N12_TX_SEMANTICS_RUN9: run48884886183,39 TX sites, mode1 2E complement sum, mode2 FD/FC additive excluding header; special28 fixed FD when flag0, FC types11/12/32/40/7D/24/41/33/29. CAN builder std<800 else ext, no DLC validation. Periodic gating not physical timing.
All eleven read. Historical claims superseded by later physical backup and integration reports where applicable. No new firmware or physical tests. Unique count pending reconciliation.