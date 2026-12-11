# Mazda BK MS-CAN telemetry cross-check

Target Mazda3 BK 2007 ZJ-VE manual automatic climate. No live access. Reopened original FW_DUMP job 145308428072 and recover.mjs; executed recoverRam and enumerated ID/pointer pairs from RAM offset 0x574 until zero sentinel. Reproduced 15 entries: 086,285,2A0,39E,3F3,400,401,433,43E,445,470,482,48B,79D,7FF. Last is prior verified no-op. Compared with external references below. Original firmware unchanged.

## Independent evidence

- 2007 workshop manual CAN signal chart (MS-CAN): https://www.mazdaspeedguide.com/i/manuals/mazda3/mazda3/b3e094055430t04 : instrument cluster outputs engine speed, vehicle speed, coolant temperature and trip information on MS-CAN. Ambient temperature originates in passenger junction box. Chart does not specify numeric CAN IDs, nor show cabin temperature broadcast. Exact European ZJ variant not captured.
- 2006 Mazda3 owner report https://support.starline.ru/communities/10/topics/127122-mazda-3-2006 : explicitly 125kbps, identifies 201 (8 bytes) speed/RPM/pedal/torque, 265 (2) turn indicators, 285 (3) ignition, 295 (7) A/C clutch status, 2A0 (4) HVAC, 420 (8) engine temperature, 433 (8) body status, 460 (8) seatbelt status; also other IDs not required for scope. Community evidence, no ground-truth byte captures in text.
- https://www.madox.net/blog/projects/mazda-can-bus/ : indexed MS-CAN table for Mazda3 lists 201 bytes 0–1 RPM with raw RPM scale, bytes 4–5 speed raw/100 km/h. Direct open of comment-page-1 failed; indexed result available. Byte order and RPM scaling must be confirmed on target. 
- https://she-devel.com/Mazda3_Controller_Area_Network_Experimentation.html : independent 2005 BK manual transmission capture reports 201,265,401,433 on MS-CAN. Notes differences between vehicles.
- https://docs.google.com/spreadsheets/d/1wjpo5WGLxsswjUi0MUDwKySKp3XejPfE5vdeieBFiGY/edit : explicitly second generation, not BK. Supports candidate 420 byte0 minus40 deg C and uncertain 433 byte2 cockpit temperature and byte6 ambient temperature. Do not transplant these formulas as confirmed BK mappings.
- https://diagnostdata.com/mazda/3/bk-facelift-2006-2009/remont/automatic-hvac-system/control-system-hvac/diagnosis/ : BK facelift cabin temperature sensor wired directly to climate control unit, existence of sensor is not proof of passive broadcast.

## Dispatch comparison

201,265,295,420,460 absent; 285,2A0,400,433 present. This is an exact table comparison, not a proof of all firmware paths or physical availability. Prior static evidence shows accept-all initial filter at 125kbps; no need identified to change hardware filter for these IDs. Prior 0x433 numeric report confirmed A=((b5&3)*64+(b6>>2)+40)&255 and B=((b5&3)*64+2*(b6>>2)-40)&255. A later trace ties first field to climate. No evidence that either is cabin temperature. Second-gen byte2 hypothesis is distinct and unverified.

## Priority

201 speed/RPM and 420 coolant are highest-value passive candidates, 265 indicators secondary. Keep candidate mappings explicit and separate from confirmed values. Need actual target capture with reference speed/RPM/coolant and invalid-state checks before use. Cabin temperature remains research only; no diagnostic commands, firmware patches, CAN transmission, or extra hardware introduced. Bootloader acceptance and flash availability remain unresolved. No modification of MT8163 Tools or AutoCAN. 
