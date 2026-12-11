# Raise CAN 0x470 steering controls and RCC clock evidence

Source: firmware MZD-RZ-05-0113-N12.upg (21916 bytes), FW_DUMP job 145308428072; AutoCAN 41.0.1.20260427. Flash base 0x08002780. Addresses below are file offsets unless RAM is explicitly specified.

## CAN 0x470 -> UART 0x12: new cross-layer finding

Recovered CAN dispatch entry 0x470 points to flash 0x08005175 (Thumb pointer), file 0x29F4.

Block 0x29C0 mask 75:
0x29F4 LDRB r0,[r0,#6]
0x29F6 LDR r1,[PC,#36] -> literal at 0x2A1C = 0x200003CB
0x29F8 UBFX r0,r0,#1,#2
0x29FC CMP r0,#3
0x29FE BEQ 0x2A10

Block 0x2A00 mask 53:
0x2A00 CMP r0,#2
0x2A02 BEQ 0x2A14
0x2A04 CMP r0,#1
0x2A06 BEQ 0x2A18
0x2A08 MOVS r0,#0
0x2A0A STRB r0,[r1]
0x2A0C B.W 0x127C
0x2A10 MOVS r0,#8
0x2A12 B 0x2A0A
0x2A14 MOVS r0,#0x31
0x2A16 B 0x2A0A
0x2A18 MOVS r0,#0x30
0x2A1A B 0x2A0A

Mapping (CAN data[6] >> 1) & 3:
0 -> UART key 0 (release)
1 -> key 0x30 (48)
2 -> key 0x31 (49)
3 -> key 0x08 (8)

File 0x127C–0x12A4 (block 0x1240 mask 61 and 0x1280 mask 71): loads literal 0x200003CC, compares the preceding current byte 0x200003CB with previous value 0x200003CC using one-byte compare helper; if changed, copies the new byte and passes ID 0x12 and length 1 to UART send helper. This is change-triggered, not a continuous stream of identical key codes. The same shared state may have other writers; do not infer physical key timing without capture.

AutoCAN RZC_Old_MZD_Decoder.java lines 1178–1249:
case 8 -> KEY_UICC_VOICE_WAKEUP
case 48 -> vendor key 302
case 49 -> vendor key 307
The decoder's neighboring cases use 302/307 in Bluetooth-related branches. Exact physical answer/hangup mapping requires vehicle capture. No speed, RPM or temperature in this particular recovered handler.

## CAN 0x482 and 0x48B candidates

0x482 -> file 0x2A20: starts with literal load that resolves to RAM 0x20001130 (block 0x2A80 mask 25, literal 0x2AA4). Extracts and merges bit fields from input bytes. The same RAM base is used by the previously recovered UART 0x41 settings-data path. 0x48B -> file 0x2AA8 also begins with packed bit-field extraction and a literal load. Exact physical meanings unresolved; no verified speed/RPM/cabin temperature here. 0x79D still unresolved.

## RCC / PLL progress

Recovered code at 0x4896 BL 0x4634 (block 0x4880 mask 67). The surrounding routine accesses RCC base literal 0x40021000 and SCB register literal 0xE000ED88. Candidate RCC clock setup near 0x4634–0x46C8. Block 0x46C0 mask 48 contains RCC and FLASH interface addresses 0x40021000 and 0x40022000, plus a 4 MHz literal at 0x46DC. Block 0x4540 mask 56 contains little-endian constants 12 MHz (0x4550), 8 MHz (0x4554), 16 MHz (0x4558), 24 MHz (0x455C). Constants alone do not establish selected clocks or CAN input frequency.

CAN_BTR write previously traced to 0x2040 and boot selector 125 to RAM 0x20000028. The 125 selector, accept-all candidate and filter findings are documented in RAISE_CAN_FILTER_TIMING.md. Exact PLL source, prescalers, active PCLK1 and selected BTR values are not yet fully verified. Avoid claiming exact physical bitrate from partial clock recovery.

## Scope and next verification

New confirmed static result: CAN 0x470 supplies steering/voice/Bluetooth-related keys, not the sought telemetry in this handler. Next prioritize CAN 0x2A0 climate path and unknown 0x79D handler, and recover RCC setup through instruction-level consistency. No original adapter firmware, MT8163 Tools, or vehicle changes. No live captures or device tests.
