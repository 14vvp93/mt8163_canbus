# Mazda BK AVR drive — CAN display control
CI: https://github.com/14vvp93/mt8163_canbus/actions/runs/50831642752 (success).
Binary SHA256 2a29efa886d90de7884ba745837a19c85493afc3861b8037cb86c164b1142130.
AVR startup copies flash 0x0F54 to SRAM 0x0100. TX function 0x071E takes standard ID in r22:r25 and 8-byte pointer in r20:r21. Standard identifier encoding at 0x065E. Main loop 0x0ED2–0x0F18 sends 0x290 (SRAM 0x01F6), 0x291 (0x01EE), 0x28F at elapsed >=251 ms. Active-low pin 2 prints CURRENT TIME (0x01BD) and selects state 1; pin 3 prints INFORMATION (0x01CA) and selects state 2; both high clears state subject to startup flag. At 0x0EF2–0x0F18 state 1 selects SRAM 0x0110, state 2 selects 0x0108, otherwise 0x0100.
| State | ID | Data |
|---|---|---|
| Neutral | 28F | 80 00 00 00 A0 00 00 00 |
| CURRENT TIME | 28F | C0 00 00 00 B0 00 00 00 |
| INFORMATION | 28F | A0 00 00 00 A8 00 00 00 |
These are statically reconstructed reference frames, not verified vehicle captures. D4 bit 3 distinguishes INFORMATION from neutral; D4 bit 4 distinguishes CURRENT TIME. D0 also changes, so isolated bit 3 is not proven sufficient. Compare Raise 0x06 and 0x26 writers, particularly other bytes and actual frame delivery. Field APK 06 00 80 short presses did not change trip page; 2000 ms rounded clock (owner report). Do not repeat clock command or change firmware without approval. No APK or firmware modifications.

## Raise comparison (stock reverse CI 50821334577)
Handler 06 at 080055E0 uses literal 200004A0 (080056E8). Record data begins at +11. Payload byte 0 bits 0,1,2,3,4 map to D0 masks 40,20,10,04,02 respectively. Bit 5 maps D4 mask 10 and D7 mask 04; bit 6 maps D4 mask 08 and D7 mask 10; bit 7 maps D7 mask 08. Payload byte 1 bit 7 updates gated D4 mask 08 and internal counter/latch, overriding the first byte bit 6 when gate is active. Thus 40 00 alone does NOT set D0 mask 20 and may clear D4 mask 08; correct combined candidate is 42 80 (D0 20, D4 08, D7 10) with gate active, or 42 00 if gate inactive. D7 side effect differs from AVR. Candidate 02 80 sets D0 20 and gated D4 08 without D7 bit 4, closest to AVR delta; 02 00 sets only D0 20. Release 00 00 clears controlled bits. Do not assume exact full payload equivalence: stock base D4=00 initially, AVR base=A0, other runtime writers exist. 26 handler shares D4/D7 masks but first byte bit 6 does not set D0. No physical test yet. No firmware or APK changes.

APK trial: replace 06 00 80 with 06 02 80, release 06 00 00 unchanged. Existing duration menu retained; begin with 200 ms parked, avoid long hold until short press verified. No Raise firmware change. Fixed release clears controlled bits; physical result pending.

## Physical result: combined candidate rejected
Owner reports 06 02 80 displays MD IN, not INFO. Previous 06 00 80 rounded clock on long hold. The 02 80 combined candidate is rejected: D0 mask 20 is an icon, not an independent INFO bit. The previous interpretation of 00 80 is superseded by the OEM manual: holding INFO/SET at least 1.5 s in clock mode rounds the hour on release. Thus the 2000 ms result is consistent with the correct key; short page switching remains unverified. Recheck ON ignition, DIS prerequisites, TX serialization, timing and 401 gate before any separately authorized test. Do not repeat the MD IN or long-clock trials. See [global LCD research](../../docs/research/display/MAZDA3_BK_LCD_GLOBAL_RESEARCH.md). Firmware unchanged.
