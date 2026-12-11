# BK source boundary review

Follow-up to RAISE_BK_FULL_PUBLIC_CAPTURE_AUDIT.md. New source searches in English, Russian and Polish; not a new full capture. Public GitHub repository search API attempts rejected by connector. Drive2 project https://www.drive2.ru/l/464985667483468677/ could not be opened. No claim to have read it.

## Source provenance and scope

Madox Part 1 https://www.madox.net/blog/2008/11/17/reverse-engineering-the-mazda-can-bus-part-1/ indexed article explicitly identifies Australian 2006 facelift automatic Mazda3, describes static and GPS-correlated driving tests. Lists RPM and speed retransmission on MS-CAN, trip data on MS-CAN, odometer on HS-CAN. Direct open failed; indexed text inspected. Does not specify which bus was used for the GPS plot; no MS speed calibration claim based on that plot alone.
Madox Part 2 https://www.madox.net/blog/2009/10/24/reverse-engineering-the-mazda-can-bus-%E2%80%93-part-2/ opened full HTML. MS-only experiment reports high-beam status and binary passenger occupancy, not an analog weight measurement; no occupancy ID/bit established there. Normal headlights not found in author's experiment. Earlier Madox table https://www.madox.net/blog/projects/mazda-can-bus/ has b4 lights/wipers hypothesis; do not treat all lighting fields as verified.
Madox table HS section (indexed https://www.madox.net/blog/projects/mazda-can-bus/comment-page-1/) gives 4F2 bytes 1–2 odometer, possibly byte0 too. This is HS candidate only; 4F2 absent from previous complete 2005 capture on both buses. No claim of MS odometer broadcast.

2007 1G workshop manual https://www.mazdaspeedguide.com/i/manuals/mazda3/mazda3/b3e094055430t04 opened lines 68–157. HS lists fuel tank level IC->PCM, generator warning PCM->IC, MIL PCM->IC, travelled distance and fuel injection amount PCM->IC, neutral and clutch switch PCM->EHPAS. MS list does not include these; includes brake fluid level, front wiper status, high beam, reverse, parking brake, A/C and rear defroster requests, buckle status, airbag/seatbelt warnings, ambient, engine speed, vehicle speed, coolant, ignition and driver information. Chart is not a full frame database; absence of a signal in list does not prove it cannot be available as an unused/undocumented field or diagnostic reading. Prior full 2005 log 430 observed on HS only (334 frames), no physical scaling established. Do not substitute 430 formulas from other Mazda generations.

## New independent project confirmation

Polish 2007 BK 1.6 diesel owner https://www.mazdaspeed.pl/forum/viewtopic.php?f=28&t=200744 (opened lines 25–47) describes own MS-CAN trip computer: 28F display control, 290/291 text, 400 trip data even with radio removed. Corroborates earlier Raise display analysis, not target gasoline variant calibration.
Another Polish BK 2008 owner https://www.mazdaspeed.pl/forum/viewtopic.php?f=28&t=209254 points to Ant0xaNSK Drive2 source; inaccessible as above.
Simulator gist https://gist.github.com/mattie47/58960704168be07dce5e5a3dc76f2d3c includes MS 125 kbps seatbelt indicator 460 with b1 A1, while captured stationary BK has A0. Candidate bit0 only, model year not established and no paired physical observations; simulator also uses wrong DLC8 for 265 versus observed DLC2, so do not copy it as a production decoder.
Later-model Pelican https://pelican.clutch.engineering/cars/mazda/3/parameters lists fuel volume definitions but explicitly lacks confirmed support for 2007 for the displayed examples. Do not adopt them as BK diagnostics.

## Conclusion

New evidence helps distinguish HS candidates from actual MS signals. No second complete BK moving/climate capture or exact BK EATC cabin numeric PID recovered in this pass. No scanner, original firmware changes, or vehicle tests. Continue with archived BK-specific source retrieval rather than treating BL/SkyActiv or simulation frames as measured BK data.
