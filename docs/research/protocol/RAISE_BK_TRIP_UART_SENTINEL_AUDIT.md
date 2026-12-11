# BK trip computer: public capture to Raise UART cross-check

Static research only, based on RAISE_BK_FULL_PUBLIC_CAPTURE_AUDIT.md (1085 identical MS 0x400 frames), RAISE_SPEED_RPM.md (firmware transfer masks), RAISE_STOCK_HOST_DECODER.md, and AutoCAN Mazda_RaiseDataDecorder.java lines 521–548 plus Util.java unsigned BE helper. Firmware version MZD-RZ-05-0113-N12, target 2007 BK ZJ-VE; capture is 2005 BK, not exact target.

Input CAN 0x400 DLC8: 01 22 FF FE 00 79 FF FE.
Recovered UART buffer mapping: output[0] preserves existing upper seven bits and replaces bit0 with input[0]&1; output[1..3] copy; output[4]=input[4]&0x1F; output[5] copies; output[6]=input[6]&7; output[7] copies.
With pre-existing upper bits zero, computed mixed-mode UART frame:
FC 0B 40 01 22 FF FE 00 79 07 FE E9
Checksum sum of length, command and payload modulo 256. Not captured on physical UART.

Recomputed in isolated JavaScript using the recovered masks and exact unsigned BE arithmetic from Java source:
- AutoCAN average speed: 34 mile/h (bit0=1), not 290 km/h and not instantaneous speed.
- Current consumption: 6553.4 L/100km; likely unavailable marker rather than a valid measurement.
- Average consumption: 12.1 L/100km.
- Range: 2046 km (0x07FE), derived by truncating original 0xFFFE. Likely unavailable marker in this fixture; not calibrated or established as a universal sentinel.
- Internal firmware current consumption word: 0x3FFE (14-bit mask), distinct from UART full 0xFFFE.

AutoCAN readCarInfo has no sentinel check; existing independent host decoder likewise returns numerical values. Range masking is lossy: 0xFFFE and 0x07FE both become 0x07FE, so original marker cannot be reconstructed uniquely from UART. Prefer retain raw values/status, distinguish candidate unavailable from confirmed physical measurement, and validate against live display before assigning universal sentinel rules. No source changes in decoder or firmware, no live device I/O. New note only.
