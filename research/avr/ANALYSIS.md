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
