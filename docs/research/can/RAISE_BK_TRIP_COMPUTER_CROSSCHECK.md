# BK MS-CAN trip computer source cross-check

## New source
https://github.com/subnebula/Mazda3-BK-Trip-Computer-V2/tree/master/canscan
Actual source files retrieved: canscan.ino (blob 87a88f5b9fa65d522015523c114432c8fd7b0e3f), mazda3BK.ino, types.h (77d779ed3b4191ed71083d3268cf3c349926cc61), canfunctions.ino, canscan.ino.analyse. CAN1.begin(CAN_125KBPS) proves configured MS-CAN rate. Author's original account of a 2006 BKs2: https://blog.nroach44.id.au/dis-on-a-mazda3-bks2.html . Fork uses earlier Madox research, so not entirely independent of that evidence. Source analysis only; no live execution.

| ID | Zero-based fields | Source interpretation |
|---|---|---|
| 201 | 0–1 BE, 4–5 BE, 6 | raw RPM, speed /100 km/h, throttle position; source gates on ignition ON |
| 265 | 0 bit5/6 | left/right indicator lamps |
| 285 | 0 bit5 | ignition ON; otherwise ACC in source |
| 400 | 0–1,2–3,4–5,6–7 BE | trip speed average/current consumption/average consumption/range |
| 420 | 0,2 | abs(raw-40) coolant candidate, modulo-256 fuel use counter candidate |
| 433 | 0,3 bit0,3 bit1 | door bits, handbrake, reverse (reverse gated on ignition) |
| 433 | 2 | guess3, unresolved |

Important limitations: 420 coolant conversion abs() destroys negative temperatures; types.h comment disagrees on offset (50 vs 40). Do not copy abs() or assert calibrated scaling. Fuel counter comment says 0.0001 L per count but display divides cumulative count by 5 for mL, implying 0.0002 L/count. Thus preserve raw counts only until validated. Madox calls 420 bytes 1–2 increasing counter, does not establish units. 65536 arithmetic checks confirmed modulo-256 delta equivalence to conditional wrap subtraction, NOT physical meaning. Multiple wraps, reset, gaps and ignition lifecycle require separate handling. First sample is baseline only. 433 byte2 not established cabin temp: source calls guess3 with uncertain comment about quarter-degree scaling. Door front-left/right assignments in source cannot be transplanted to target LHD without verification. 400 full word average speed differs from Raise interpretation (b0 bit0 unit, b1 average speed); retain profile distinction.

Madox indexed MS-CAN table https://www.madox.net/blog/projects/mazda-can-bus/comment-page-1/ corroborates 201 and turn bits, but direct opening failed. Original author documents 401 as beep response, compatible with recovered Raise 401 gate, and reports 400 present even when DIS disabled. No new live INFO commands.

## PJCan and EATC follow-up
Retried official PJCan PDF at https://pj82ru.github.io/pjcan41-app/manual/pjcan_4_1.pdf and GitHub raw mirror; web and container download unavailable, no manual contents inspected. Public PJCan channel https://www.youtube.com/channel/UCIZtFibaZM9OSlJew9qp8fw lists BK demonstrations; https://t.me/pjcan/3629 and 4PDA https://4pda.to/forum/index.php?showtopic=1011026&st=3360 corroborate BK product support, not cabin sensor provenance. No numeric EATC sensor PIDs confirmed by repeated BK-specific FORScan search. Existing source checkpoint RAISE_BK_EATC_DIAGNOSTIC_COVERAGE.md retained. Do not equate later-model CABIN_TEMP with BK. Next prioritize obtaining actual PJCan manual or existing BK EATC trace, and add these candidate fields to passive raw capture validation plan. No device commands, firmware changes, flashing or MT8163 Tools modifications.
