# Passive telemetry UART extension: framing conflict audit

Static/offline research on MZD-RZ-05-0113-N12. Reopened RAISE_UART_TX_PROFILES.md, RAISE_CAN_RX_PIPELINE.md, RAISE_PASSIVE_OBSERVER_ABI.md, RAISE_ARM_TELEMETRY_PROBE.md, RAISE_CLOCK_CAN_TIMING_VERIFIED.md, firmware/raise_uart_host_parser.mjs, firmware/raise_stock_host_decoder.mjs and Mazda_RaiseDataDecorder.java.

## Existing transport and observation
The existing 20-byte CAN record observer is a standalone 210-byte ARM object with 27-byte state; proposed ABI wrapper adds 24 bytes. No linked placement. Initial CAN filter accepts all IDs, nominal 125kbps. The 201/420/265 frames are observed in an external 2005 BK log, absent from recovered dispatch. Observation before dispatch is preferable to resizing the 15-entry RAM dispatch table, whose adjacent data and sentinel must be preserved. Exact target calibration remains pending.

## New transport constraint
In selector 2 with RAM 0x200003B6=0, stock send function 0xDFC routes only 11,12,32,40,7D,24,41,33,29 (hex) to FC length-prefixed framing; 28 uses fixed FD; other commands use length-prefixed FD. Enumerating all 256 codes in an isolated JS calculation gives 9 FC, 1 fixed FD, 246 length-prefixed FD. These counts describe the function's routing rules, not actually used command IDs.

The current independent mixed-profile parser treats every FD as fixed six bytes. Reimplemented its exact buffering/checksum loop in isolated JS and exercised the following deliberately synthetic counterexample (DE is a test value, NOT an allocated command):
FD 0B DE 00 00 E9 00 00 00 00 00 D2

The full length-prefixed checksum D2 is correct. The first six bytes also pass the fixed FD checksum (0B+DE+00+00=E9 modulo 256). Mixed parser returned fixed payload [11,222,0,0], not the eight-byte telemetry payload. Appending stock FC 04 12 11 27 correctly produced the key frame after the false fixed frame. Standard-only parser returned command DE and all eight intended bytes. Thus checksum alone cannot disambiguate the profiles. No physical serial traffic.

In AutoCAN Mazda_RaiseDataDecorder.java ParseData (449 onwards), FD handling uses angle (byte2=29 hex) or EQ (31 hex), otherwise conditional ReadAirInfo. ReadAirInfo interprets byte1 as temperature and byte2 as climate flags. Therefore arbitrary FD extension frames reaching this method could cause false climate status (actual upstream packetization/guards need verification). The synthetic example is not a physical Android result.

## Design recommendation, not implementation
Do not reuse a stock command, send arbitrary new ID through stock helper, switch global mode, or make an ambiguous auto-detect parser. Investigate upstream MCU/Android transport and command dispatch for a distinct FC extension namespace and verify that stock Android paths safely ignore it before considering any firmware modification. If no safe namespace exists, prefer a separately negotiated independent host protocol. Existing 19200 8N1, 256-byte TX ring, synchronous send and stock priority constraints remain. No command allocated, no firmware/decoder change, no flashing or CAN transmission. This audit is a new documentation-only result.
