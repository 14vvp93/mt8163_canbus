# N12 IRQ audit

Reference: RT-Thread/rt-thread, master, bsp/n32/n32gxx_lxx/libraries/N32G43x_Firmware_Library/CMSIS/device/n32g43x.h.
CMSIS defines four priority bits. External IRQ + 16 = vector index.

| Peripheral | IRQ | Vector | Stock vector_report.json candidate file offset |
|---|---:|---:|---|
| CAN TX | 53 | 69 | not established |
| CAN RX0 | 54 | 70 | 0x2178 |
| CAN RX1 | 55 | 71 | not established |
| CAN SCE | 56 | 72 | 0x2264 |
| TIM4 | 30 | 46 | 0x48C8 |
| USART1 | 37 | 53 | 0x4C50 |

Offsets are preferred structural decode candidates, not proof of handler identity.
USART1 peripheral reference independently corroborated by vector report.
CAN RX0 candidate is near the known FIFO reader at 0x21D4.
IRQ 20 is USB_HP in this SDK, not CAN RX0. Do not reuse STM32 shared USB/CAN IRQ assumptions.

Exact Pocket Link N12 silicon, vector handler disassembly and NVIC grouping remain unverified. No physical NVIC writes authorized. Candidate priorities must be selected for the new firmware, not assumed to match stock.
