# SimpleSoft Settings mode — owner observation

Owner reports long steering MODE displays `Settings` on the small factory LCD; NEXT then advances trip pages. Earlier owner reports long NEXT resets. Exit gesture, PREV behavior in this exact mode, and operation with Android disconnected are not newly verified. ESP32 capture is last resort per owner.

This suggests an adapter-side modal key mapping plus text notification, not proof of a separate vehicle CAN Settings command. Existing [global research](MAZDA3_BK_LCD_GLOBAL_RESEARCH.md) independently supports 28F D4 mask08 INFO and 290/291 text. [MZD-SS-02 demonstration](https://www.youtube.com/watch?v=9AQkV0cRWV0) is a related model, not verified RP5-MZ-002 protocol. No SimpleSoft source or exact raw frame obtained. Do not use BL Settings menu as BK evidence.

Firmware-first next steps: inspect existing ADC key route and 433/401 gates, then qualify installed V0113 patch state and 28F scheduler. Separate modal key mapping from actual INFO delivery. Consider a bounded diagnostic UART telemetry extension exposing seen401 and actual scheduled 28F bytes without changing CAN output, if existing bridge cannot expose TX. Compare cold template D4=00 against OEM examples 20/28 and AVR A0/A8; do not assume bit80 is DIS enable. A previous long INFO rounded the clock, so complete lack of INFO support is not established. Keep 400 data decoder separate from physical page control. Do not flash until candidate patch and offline tests are reviewed. No firmware change in this documentation commit.

## Automatic exit

Owner additionally confirms automatic exit from Settings, estimated 5–10 seconds; exact duration and whether key activity restarts it are unknown. Candidate Raise policy: 10 seconds inactivity, restart on handled key, return to ordinary media mapping on expiry. This is a proposed behavior, not measured SimpleSoft timing. No firmware changes.

## Raise LCD label

Owner explicitly selects `TripComputer` (12 ASCII characters) instead of `Settings` for our Raise mode. Existing 7+5 text convention: 290 C0 + `TripCom`; 291 87 + `puter` + two spaces. Preserve SimpleSoft's observed Settings label in historical evidence. Restore previous display ownership on exit. Label transmission not implemented or hardware-tested yet.

## Owner LCD layout clarification

The trip-computer values appear in the left field of the small LCD, separately from the center text (Settings on SimpleSoft, TripComputer on Raise). Keep the center label throughout active mode; NEXT/RESET affects INFO via 28F without relinquishing 290/291 text, and physical display behavior remains to be tested. The previous temporary entry-only label assumption is superseded.

## Immediate manual exit (owner requirement)

Long MODE enters TripComputer from normal mode. Short MODE while in TripComputer exits on release, consumes that press without issuing a media/source change, cancels pending INFO gestures, and restores normal steering media mapping and base center text. Long MODE while already active keeps it active. The 10-second inactivity timeout remains a fallback. PREV-long reset and NEXT-short advance are unchanged. No extra CAN command or Android dependency. Physical behavior remains unverified.
