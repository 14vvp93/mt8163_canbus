# CAN 0x2A0 climate conversion and CAN 0x79D status handler

Source: MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072. Flash base 0x08002780. File offsets below. Static partial block recovery; no actual capture.

## 0x2A0

Dispatch entry 0x08004CCD -> file 0x254C. Block 0x2540 mask 49: function starts PUSH {r4-r7,lr}; LDRB r1,[r0]; LDR r2 at 0x2550 resolves literal 0x2704 = RAM 0x200003FC; LDR r1 at 0x2554 resolves 0x2700 = RAM 0x20001164. Initial operations conditionally modify bit fields in both buffers. The latter is not established as a cabin sensor buffer.

Block 0x2680 mask 70:
0x2698 LDRB r3,[r0,#2]
0x269A UBFX r3,r3,#3,#3 (candidate; exact bit range requires independent disassembly)
0x269E STRB r3,[r2,#3]
0x26A0 LDRB r2,[r0,#1]
0x26A2 AND r6,r2,#0xF
0x26A6 LSRS r2,r2,#4
0x26A8 ADD r2,r2,r2,LSL #2
0x26AC ADD r2,r6,r2,LSL #1
0x26B0 CMP r2,#60
0x26B2 BLO 0x26B8
0x26B4 SUBS r2,#60
0x26B6 B 0x26CC

This is a BCD-like conversion: decimal_value = 10*(data[1]>>4)+(data[1]&15), without an explicit BCD validity check in this fragment. For >=60, subtracts 60. Below 60, subsequent conditional branches test input data[2], and another path subtracts 30. Exact complete formula not yet validated due to partially recovered middle blocks and register liveness (including r2). Do not assign physical units based on the arithmetic alone.

Block 0x26C0 mask 38 candidate repeats a nibble-based calculation and includes 0xFE sentinel and multiply-by-two operations. There are uncertainties in branch/register consistency at the join with 0x2680; do not treat the entire block as a verified decoder.

AutoCAN Mazda_RaiseDataDecorder.java ReadAirInfo lines 564–620 independently interprets fixed FD packet data as setpoint (AMB=0) or outdoor temperature (AMB=1), not measured cabin temperature. The mapping of CAN 0x2A0 through RAM to that UART packet is not yet fully established. The BCD-like field is a useful capture target, not proof of measured cabin temperature.

## 0x79D

Dispatch entry 0x080053D9 -> file 0x2C58.
Block 0x2C40 mask 28:
- 0x2C5C loads RAM literal 0x20000404, sets bit 0 in its first byte.
- 0x2C66 loads RAM literal 0x200000EC, tests its bit7 (LSLS #24), conditionally skips status updates.
- 0x2C6E reads data[0]; 0x2C70 loads RAM 0x200000EB; 0x2C72 tests bit0 (LSLS #31).
- 0x2C78 ORR #8, alternate BIC #8. Continuation 0x2C80 has two plausible masks 34 and 38; both store first updated status byte and implement further bit tests, but differ in flags and calls. Do not resolve those differences without stronger evidence.
Block 0x2CC0 mask 112: bit set/clear operations on the same status byte, return at 0x2CD8. Literals at 0x2CDC,0x2CE0,0x2CE4 match above.

Evidence supports a status/flag handler, with unresolved hardware/service side effects in its middle branch, not a confirmed numerical telemetry handler. No diagnostic query capability proven.

## Next experiment

Passively log CAN 0x2A0 while changing climate setpoint, selecting AMB display and allowing actual cabin temperature to vary independently. Correlate each field and UART output. This distinguishes requested temperature, outdoor sensor and cabin sensor without transmitting any unknown commands. Until real data or further verified code establishes meaning, do not label BCD-like input as cabin temperature. Speed/RPM remain unresolved. No changes to original firmware or MT8163 Tools.
