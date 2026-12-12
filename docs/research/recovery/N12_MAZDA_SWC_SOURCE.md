# Mazda BK steering switch source audit

Baseline 1c50414, offline regressions #52 (48948095195) and #53 (48948113374) both passed. User challenged the ADC assumption: steering controls appear to work through CAN in the installed system. Distinguish vehicle switch wiring, adapter input, CAN traffic and head-unit delivery.

## All initialized CAN RX entries reviewed

Cross-check N12_IMAGE_INVENTORY.json dispatch against all 15 CAN sections of N12_PROTOCOL_LISTING_RUN7.txt, with case-insensitive IDs. Original image already SHA-gated by prior analysis; no new original binary disassembly in this pass. Entries and destinations are file offsets.

| ID | Entry | Key-related finding |
|---|---|---|
| 086 | 24AC | Numerical transform, no key callback |
| 285 | 2520 | Status/presence |
| 2A0 | 254C | HVAC packed fields |
| 39E | 2708 | Status bit with 433 gate |
| 3F3 | 2730 | Six-byte record |
| 400 | 276C | Numeric/record state |
| 401 | 27E0 | Sets CF presence, enables conditional INFO route |
| 433 | 2808 | Sets D0 inhibit and status/numeric fields |
| 43E | 2860 | Status bits |
| 445 | 28F0 | UART33/32, compare/copy |
| 470 | 29F4 | Only direct CAN key route to UART12 |
| 482 | 2A20 | Packed settings fields |
| 48B | 2AA8 | Packed settings fields |
| 79D | 2C58 | GPIO/status; calls 3D16 and 187C, not key callback |
| 7FF | 1876 | BX LR |

The 470 handler uses d[6] bits1..2 and emits only 00/30/31/08 (hex) through 127C and 12A0; it cannot encode raw 11/12/13 MODE/PREV/NEXT. Other CAN handler local listings have no call to 47B4 or 3D64; 445 invokes TX for types32/33, 79D invokes GPIO helpers. 401/433 affect INFO routing but are not button event sources in these handlers. This is bounded to initialized dispatch and reviewed local code, not proof about all dynamic state, alternate firmware or every vehicle bus frame.

ADC path: normal periodic calls 3DF4 with selectors 4 and 10; 4564 -> 46E4 classification -> 3D64 -> 3DB8 indirect -> 47B4 -> UART12 or 28F data[4] bit3 when the gate permits. CAN470 has independent current/previous RAM CB/CC; ADC callback uses D1..D4. These can converge on UART12 without sharing input transport.

## Independent vehicle electrical evidence

Mazda3 BK facelift service data, [audio control switch inspection](https://diagnostdata.com/mazda/3/bk-facelift-2006-2009/remont/entertainment-systems/entertainment-system/other/) specifies resistance between switch terminals. [Audio troubleshooting](https://diagnostdata.com/mazda/3/bk-facelift-2006-2009/remont/entertainment-systems/symptom-troubleshooting-entire-audio-system/other/) identifies audio connector N (ST SW1) and P (ST SW2) and direct continuity to switch connector C and D. These are service-data reproductions, not a capture of the user's wiring. An indexed 2007 factory manual mirror links the inspection page 2849 but the original PDF was inaccessible in this pass.

Assume a ratiometric 12-bit ADC, 1 kOhm pull-up, switch resistance to return, ideal divider: ADC=floor(4095*R/(1000+R)). Computed endpoints independently and compared to recovered selector4 inclusive bins.

| Switch | Service R (ohm) | Calculated ADC | Stock bin | Raw hex |
|---|---:|---:|---:|---:|
| VOL- | 51–56 | 198–217 | 112–379 | 15 |
| VOL+ | 140–154 | 502–546 | 380–751 | 14 |
| AUTO SCAN | 286–315 | 910–980 | 752–1218 | 13 |
| PRESET | 534–589 | 1425–1517 | 1219–1822 | 12 |
| MODE | 985–1080 | 2032–2126 | 1823–2463 | 11 |
| MUTE | 1940–2130 | 2702–2786 | 2464–3086 | 16 |
| OFF | 4800–5290 | 3388–3443 | 3087–4095 | idle |

All seven ranges fit, including both endpoints. Nominal 1 kOhm is a plausible hypothesis, not measured component value: under ideal model pull-up >743.183 and <=1227.603 ohm also places every tolerance endpoint in its corresponding bin (lower bound strict before rounding). No actual pin, ADC reference, circuit topology or component value claimed. OEM AUTO SCAN/PRESET names are not independent proof of PREV/NEXT direction in a given head-unit profile.

## Consequences and next

Strong independent correlation of selector4 with BK resistive audio switches; no known CAN RX MODE/PREV/NEXT in this exact stock image. User-observed CAN delivery may mean adapter UART delivery to Android, separate CAN source, different wiring or profile. Do not dismiss observation or assume adapter is physically connected to the analog switch pair. Check harness routing N/P -> adapter input vs head-unit KEY wires; correlate read-only CAN/UART traces and ADC diagnostics (UART9A) if available, without transmitting or entering diagnostic mode. Preserve distinct ADC and CAN key paths; no speculative CAN ID or runtime change. Next offline package trace ADC hardware configuration and diagnostic payload to pin/connector evidence, and inspect archived capture coverage. No device TX, flashing, Android edits or changes to public_worker.
