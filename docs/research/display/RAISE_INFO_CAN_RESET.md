# Raise INFO CAN wire mapping and reset hypothesis

Firmware source: MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072. Static analysis.

## Verified memory layout

Decompressed initial RAM, 0x200004A0 (20 bytes):
8f 02 00 00 00 00 00 00 08 00 00 80 00 00 00 00 00 00 00 00

Consistent with STM32 standard peripheral library CanTxMsg layout: StdId at offset 0 (0x28F), ExtId at +4, IDE +8, RTR +9, DLC +10, Data +11? IMPORTANT: the recovered bytes have 08 at offset 8, not 10, and the first nonzero payload byte at +11. Thus the struct is not established as the stock STM32 CanTxMsg. The working layout is ID at +0, length field candidate +8, data starts +11, based on adjacent text frames and corroborating external bit mapping. Do not equate this with the stock library layout.

CAN 0x290 at 0x200004B4 contains 08 00 00 C0 52 61 69 73 65 20 54 00 starting at offset 8. CAN 0x291 at 0x200004C8 contains 08 00 00 87 65 63 68 20 20 20 20 00. The 7 ASCII bytes after initial control byte independently support data start +11. INFO byte at 0x200004AF is data[4], mask 0x08.

## Firmware behavior

At 0x27E0, mask 42: LDR r2 with literal 0x2800 = 0x200003B4; MOVS r1,#1; STRB r1,[r2,#27] -> gate 0x200003CF. Reads CAN input byte 3 and tests bit 1 by LSLS #30, maps it to bit 6 in a different status byte. Do not infer semantics of that status byte. Gate and latch start zero in recovered initialized RAM.
At 0x2F24–0x2F66 (masks 60 and 62): UART 0x06 payload byte 1 bit7 updates latch and cyclic counter once per new press. When gate nonzero, sets output data[4] bit3 on press and clears it on release. No duration-dependent reset branch here.
Periodic transmit candidate at file 0x4E90–0x4ED0 (masks 36 and 47) increments halfword at RAM 0x200003E6, branches on counter values 2,4,6,8; loads literal 0x200004B4 at 0x4ED8 and offsets +20,+40,-20 to select adjacent TX structures 0x290/0x291/0x292/0x28F. Absolute tick period remains unknown.
Literal/cross-reference scan does not establish how the cyclic INFO counter is used elsewhere.

## Independent external corroboration

- https://www.madox.net/blog/projects/mazda-can-bus/comment-page-1/ — YeYuS comment 2011-09-09, Mazda3 2005 Bose: 0x28F byte index 4 mask 0x08 INFO, mask 0x10 CLOCK. Community capture, not Mazda specification.
- https://www.mazdaspeed.pl/forum/viewtopic.php?f=28&t=200744 — 2017 report, 2007 Mazda3 BK 1.6 diesel, MS-CAN 125 kbit/s, 0x28F radio/display control; 0x290 and 0x291 display text, 0x400 trip data.
- https://www.mazdausa.com/siteassets/global-resources/vehicle-resources/owner-manuals/2007/mazda3/2007-mazda3-owners-manual.pdf — 2007 Mazda3 manual pp. 6-57 to 6-60: short INFO changes mode; holding INFO >1 second resets average fuel economy or average speed. Current consumption and range are not described as resettable. Manual is North American; exact applicability to user's EU car is not proven. Text retrieved, page screenshot endpoint unavailable.

## Implications

Strong hypothesis: use same INFO state for short selection and long reset rather than searching for a separate reset opcode. The adapter firmware contains press/release semantics and a periodic TX path; the receiving display may distinguish durations. For offline simulation, model a hold >1 second (e.g. 1.5 seconds as a test parameter, not a measured SimpleSoft duration). Verify on parked vehicle before treating as supported; actual gate, periodic frame visibility and receiver reset behavior remain untested. Native PREV operation remains unidentified; do not assume four forward pulses are equivalent (actual cycle order and page count unknown). No changes to adapter or MT8163 Tools; no live traffic transmitted.
