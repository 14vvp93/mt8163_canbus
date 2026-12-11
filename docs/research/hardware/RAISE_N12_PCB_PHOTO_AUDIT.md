# Raise N12 PCB photo inspection

2026-12-07. Original user photographs 1000027723.jpg (front) and 1000027722.jpg (rear) reopened and inspected, including 4x enlarged service header crop. No continuity or voltage measurements.

## Observations
- Front: 48-pin package, user-confirmed marking POCKET LINK N12 2504 THF 03007. Pin-1 dot visible near upper left of package in original orientation. Crystal marked 24.000 MHz. User reports SOP-8 SIT1044T CAN transceiver; marking not independently legible in these photos. Regulator marking appears 78M08. Numerous unpopulated footprints, including near 20-pin connector. No discrete populated SPI display controller apparent; firmware SPI functions might support another board option, not proven. Rear: no visible external memory IC; discrete small devices and passives, marking E327899, 94V-0, ZKD-2, 2521. These are not MCU identifiers.
- Five-hole header: front left-to-right square pad 1, round pads 2–5; RST silkscreen over pad 5. Mirrored on rear. Visible traces head toward MCU region from pads 1, 2 and 4; exact endpoints and electrical net assignments not established. Pad 3 unresolved. RST label is evidence, not verified continuity. Do not assign VCC/GND/SWDIO/SWCLK from generic header conventions.
- Prior decoded firmware GPIO: PA11 input pull-up AF1 field, PA12 alternate push-pull AF1, USART PA9/PA10 AF4, SPI PA5/PA7 AF0 with PA2/4/6 controls. Physical routing not established. SPI driver presence alone is not proof of a populated SPI peripheral. Unknown output pins must not be driven in a new HAL until validated.

## Next checks
When physical access available, identify GND using unpowered continuity to known ground, trace each header net to MCU pads and compare candidate package pinouts, then measure logic supply using safe bench setup. No programming, erase, option-byte changes or guessed wiring. Exact MCU and read protection remain unresolved. No firmware changes.
