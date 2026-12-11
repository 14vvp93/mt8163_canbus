# Raise UART 0x9A is local ADC telemetry

Source MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072. File offsets throughout. Offline static analysis; no firmware modification.

## Recovered routine and corroboration

Enumerated all 128 block permutations; coherent candidate masks (decimal) 0x3F00=81, 0x3F40=102, 0x3F80=23, 0x300=49, 0x3C0=25. Prior mask 0x2C0=68 corroborated. Actually compiled the recovered byte ranges as ARM Thumb objects with clang and disassembled with llvm-objdump in this pass, including 0x3F3C–0x3FAB, 0x2DE–0x340 and 0x3C8–0x400. No global recovery-map promotion.

Literal pool: 0x3FAC=0x40020800 (N32 ADC base), 0x3FB0=0x2000002C, 0x3FB4=0x20000C64.

Function 0x3F3C preserves input channel in r4. Calls 0x324 with ADC base, channel, rank1, sample-time selector7; calls 0x3C8 with enable1; polls 0x3F8 with flag2 until nonzero; calls 0x2DE with flags2 and 0x10; calls 0x3F2 for conversion value. Writes result as word to 0x20000034.
- 0x324 prefix compares channel18, channel9 and computes sample time shift 3*(channel-10) for higher channels, matching N32 ADC_ConfigRegularChannel. Rest of this driver not recovered here.
- 0x3C8 sets/clears mask 0x500000 in ADC+8, matching ADC_EnableSoftwareStartConv.
- 0x3F8 reads status at ADC+0 and tests caller mask (prefix).
- 0x2DE writes 0x7F & ~flag to ADC status, matching ADC_ClearFlag.
- 0x3F2 reads ADC+0x4C and returns low16, matching ADC_GetDat.

Reference: RT-Thread N32G43x SDK CMSIS/device/n32g43x.h and n32g43x_std_periph_driver/src/n32g43x_adc.c under https://github.com/RT-Thread/rt-thread/tree/master/bsp/n32/n32gxx_lxx/libraries/N32G43x_Firmware_Library

## Payload mapping

At 0x3F80, load buffer 0x20000C64:
- channel 4: byte3=1, byte4=result>>8, byte5=result low8.
- channel 10: byte0=1, byte1=result>>8, byte2=result low8.
- other channels: no update of these fields.
- bytes6..8 not explained by this routine.
All paths tail-call 0x0DFC with ID0x9A and length9 at 0x3FA6. This is a local ADC measurement path, not CAN RX record forwarding.

The service path from prior RAISE_SERVICE_97_CAN_RX_XREF.md also calls ADC function 0x3F3C twice: at 0x51BE (cross-block BL, 0x5180 mask76 candidate + 0x51C0 mask81), r0=4, and at 0x51C4 (mask81), r0=10. Both channel calls match the explicit payload branches. Service routine sends the same nine-byte buffer later at 0x5278. Exact electrical sources of ADC channels, scaling, and bytes6..8 remain unknown. Do not infer vehicle battery voltage or cabin sensor reading merely from ADC data.

## Consequences

The previously observed adjacency to CAN RX staging RAM is incidental in this recovered writer. No raw CAN sniffer demonstrated by 0x9A. Remaining possibilities are indirect or computed access paths not excluded by literal scans, or existing application CAN handlers. Prioritize identifying the remaining MS-CAN handlers and their payload fields rather than further peripheral-driver recovery. No hardware measurements, live UART/CAN commands, flashing or MT8163 Tools modifications.
