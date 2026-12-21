# N12 GPIO and connector investigation inventory

2026-12-21. Documentation-only consolidation of original V0113 static evidence, not a fresh binary execution. Source identity and offset convention follow [vehicle output audit](RAISE_VEHICLE_OUTPUT_PATHS.md): UPG SHA256 263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074, file offsets, flash base 08002780.

| MCU net | Firmware role | Evidence offsets | External connector |
|---|---|---|---|
| PA2 | SPI framing selector | 4110,4120,41D6,41F2 | Unknown |
| PA3 | ADC4 steering input candidate | 050A | Unknown |
| PA4 | SPI framing selector | 4100,4118,41CE,41E0 | Unknown |
| PA5 | SPI1 AF0 clock | 40D0 | Unknown |
| PA6 | SPI framing/strobe | 40F0,41BA,420E,425A,426E | Unknown |
| PA7 | SPI1 AF0 data | 40DE | Unknown |
| PA8 | software serial clock candidate | 1160,116E | Unknown |
| PA9 | USART1 TX AF4 | 0C2C | Unknown |
| PA10 | USART1 RX AF4 | 0C40 | Unknown |
| PA11 | CAN RX AF1 | 06C4 | Unknown |
| PA12 | CAN TX AF1 | 06D6 | Unknown |
| PB0 | controlled output, delayed EB2 path and service path | 08EC,4FCA,4FD4,50C6,513C,516C | Unknown |
| PB1 | ADC10 second analog input | 051A | Unknown |
| PB12 | output, reset low | 095A,096E | Unknown |
| PB13 | output, set high in reset-state routine | 0908,50DC | Unknown |
| PB14 | software serial final pulse | 1188,1196 | Unknown |
| PB15 | software serial data, LSB first | 1152,1158 | Unknown |
| PC13 | controlled output | 0920,12CA,2CA4,2CB0,50D0 | Unknown |

18 nets with evidence, not a complete package or connector map. PB14/PB15/PA8 transfer at 112C..119A shifts eight bits LSB first, calls delay helper with 0x640 between clock transitions, then pulses PB14. No proven delay unit, peripheral destination, or initialization of these three nets in the audited direct GPIO init sites; reachability and board population require further verification.

## Prioritized output investigation

PB0 EB2 delayed assertion on invocation 41 from zero, immediate reset on clear; CAN433 B3 bit1, fallback 39E B2 bit7 and 79D B0 bit2 feed the state. PC13 immediate set/reset from 79D B0 bit2, separate set at 12CA after software serial call. PB12 low at 096E, PB13 high at 50DC. No ACC, reverse or illumination assignment justified yet. The 513C..5196 service branch toggles PB0 and PA2/4/5/6/7; 5202..526E reconfigures PA2/4/5/6/7. See ADC diagnostic audit; do not activate this route in vehicle.

## Coverage and limitations

[GPIO call audit](RAISE_GPIO_CALL_AUDIT.md) lists 20 init, 4 defaults, 24 set and 22 reset candidates, including tail branches; these are candidate call sites, not a proof of exhaustive GPIO access. [SPI model](../display/N12_SPI_MODEL.md) and [segment transport](../display/RAISE_SEGMENT_TRANSPORT.md) establish logical packet and framing paths, not physical destination. [PCB audit](RAISE_N12_PCB_PHOTO_AUDIT.md) does not establish connector continuity. Next: use reachable CFG and direct MMIO accesses to distinguish runtime versus unreachable paths, recover service entry conditions and trace PB12/PB13 consumers. Record unknowns explicitly; no assumed electrical polarity or pin numbering. No firmware, APK, hardware, or CI changes in this documentation batch.
