# BK HVAC and MS-CAN source follow-up

Follow-up to commit d09b429. Scope: public sources for BK 2006–2007, no new capture or firmware/scanner changes. Byte indices are zero-based.

## Source evidence

- https://support.starline.ru/communities/10/topics/127122-mazda-3-2006 — owner-reported 125 kbit/s frames: 201/8 RPM, speed, torque and accelerator; 265/2 indicators; 285/3 ignition; 295/7 A/C clutch; 2A0/4 HVAC; 420/8 coolant; 433/8 body; 460/8 belt; 4F3/8 and 4F4/8 VIN. No byte definitions or raw logs provided; model year 2006, exact trim unknown. VIN and clutch mappings remain owner-reported, not verified.
- https://www.madox.net/blog/projects/mazda-can-bus/comment-page-1/ — indexed MS table for the Australian 2006 facelift: 201 bytes 0–1 RPM, 4–5 unsigned speed /100 km/h; 265 byte 0 masks 0x20 left, 0x40 right; 433 byte 2 temperature /4 explicitly a guess. Direct page access failed, indexed excerpts only. RPM scale and sentinel handling require validation on target ZJ. Do not adopt torque or pedal formula from HS table automatically.
- https://blog.nroach44.id.au/dis-on-a-mazda3-bks2.html — independent 2006 BK project confirms 28F display and key state, 290/291 text, 400 trip data; 401 beep interpretation from author's observations. 28F byte 4 idle 0x20, SET 0x28, CLOCK 0x30; release edge matters. Not a climate decoder.
- https://www.mazdaspeedguide.com/i/manuals/mazda3/mazda3/b3e094055430t04 — factory MS signal chart confirms speed/RPM/coolant gateway, ambient temperature from PJB, A/C status display request from climate unit. No cabin-temperature broadcast explicitly listed.
- https://www.mazdaspeedguide.com/i/manuals/mazda3/mazda3/b3e070261190t03 — BK climate unit reads and filters cabin sensor; DTC B1251/B1253. Documents DTC retrieval but does not establish a numeric cabin PID.
- https://diagnostdata.com/mazda/3/bk-facelift-2006-2009/remont/automatic-hvac-system/control-system-hvac/diagnosis/ — cabin sensor is a wired climate-unit input, not proof of CAN broadcast.
- https://docs.google.com/spreadsheets/d/1wjpo5WGLxsswjUi0MUDwKySKp3XejPfE5vdeieBFiGY/edit — BL (second generation), not BK. 2A0 climate display layout and 433 byte 2 cabin temperature hypothesis are cross-generation candidates only. 295 described as rear defrost in BL, conflicting with BK owner report; multiple flags possible, unknown. Do not copy the BL temperature offset or HVAC byte formulas into a BK decoder.

## Result

Strong source evidence for MS speed/RPM, 201 speed scaling and indicator masks. The actual cabin temperature signal is unresolved; 433 byte 2 is a candidate only. 2A0 is reported to be climate control; setpoint and actual temperature must be distinguished. No second complete annotated driving/HVAC BK capture, no exact numeric diagnostic PID recovered in this pass. No tests on the target vehicle or Raise UART forwarding verification. No application or firmware changes.
