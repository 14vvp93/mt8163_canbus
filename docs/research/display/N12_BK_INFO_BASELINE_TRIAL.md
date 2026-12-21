# V0113 BK radio-face baseline and independent center text trial

2026-12-21. Parent bab9206ea3a4ffbe158438ab7577fe2c6aeb46e2: integration #104, offline #295 and public replay #69 all succeeded. Owner's short INFO test under ignition ON had no visible response; SimpleSoft can cycle native pages.

## Source reconciliation

- [subnebula BK Arduino implementation](https://github.com/subnebula/Mazda3-BK-Trip-Computer-V2/blob/master/canscan/mazda3BK.ino#L241-L332), blob 96efb641b22ab7adecabd5bf48c8afda80bb6cb3: D4 neutral 20, SET/INFO 28, CLOCK 30, experimental DISON A0; sends 28F then 290/291. Based on NRoach, not independent evidence of INFO.
- [Original 2006 BKs2 DIS report](https://blog.nroach44.id.au/dis-on-a-mazda3-bks2.html): release to the radio idle state is required. [Independent Toronto Mazda3 stock capture](https://www.torontomazda3.ca/forum/showthread.php?36959-Trip-Computer-w-Aftermarket-Deck-%28Any-Mazda-techs-out-there-%29) supports D4 20/28; bit80 also varies with text content.
- [CANBus-Triple Mazda LED](https://github.com/CANBus-Triple/CANBus-Triple/blob/06375512c6184c8c3bc5180c49cf7e08660ed7cc/avr/examples/CANBusTriple_Mazda/MazdaLED.h): separate timed text override, same C0/87 text prefixes; not verified BK native INFO and uses a different 28F formatting template. Do not copy its unrelated CAN outputs.
- [Pinned Raise cold 28F](N12_CAN_LCD_TEMPLATES.md): D4=00. The prior autonomous overlay generated 00/08/00 from that default. The common BK 20/28/20 sequence is a plausible compatibility difference, not proof that bit20 is a DIS enable or the actual failure cause.

## Minimal functional-trial change

During qualified local TripComputer mode only, OR mask20 into the existing copied low-INFO 28F template, and mask08 while the already bounded INFO pulse is active. The stock high INFO case, other D4 bits, all other bytes, scheduler, fresh 401 and stock gate are retained. Queue acceptance starts the pulse/release timing; never manufacture 401 or claim bus ACK. Exit and gate loss restore the current unmodified stock record. Do not send A0 as a guessed enable code or change CAN cadence.

Owner correction: the stock trip values are in the left field of the small LCD; the mode label is in the separate center text field. Keep TripComputer visible throughout the local mode, including NEXT/reset and the full INFO pulse/release. Restore current stock center text only on mode exit, 10 s inactivity expiry, or qualification loss. One shared mode flag controls the center-text overlay; no redundant label state. The earlier assumption that the label masked the trip values was incorrect. Retain previously selected Raise PREV-long reset and NEXT-short page advance; SimpleSoft long NEXT is historical reference, not a confirmed Raise raw-key remapping. No changes to media behavior or Android dependency. The native LCD may still show stock text; physical arbitration and page change are not established.

Target-wrapper test extends both compile profiles: actual TX bridge path for 290/291, 292 preservation, baseline/high/low sequence, unrelated-bit preservation, queue rejection, stock-high conflict, label persistence during/after NEXT and RESET, and restoration on mode exit, idle expiry and gate loss. This is an unqualified bench candidate; no physical operation, flash approval, or claim of native INFO response. If still no response, prioritize actual outgoing frame/401 observation rather than another blind bit. Independent recovery and separate authorization remain deployment gates.

## Manual exit correction

Owner requires long MODE to enter, short MODE to exit immediately on release rather than waiting. The active-mode short press is consumed locally; subsequent presses use the normal stock media path. Keep long MODE in active mode as a no-op, and retain the 10 s inactivity fallback. The existing EXIT action clears pending and active INFO state and returns text/28F output to current stock records. No generic gesture policy or CAN mask change. See [owner mode requirements](N12_SIMPLESOFT_SETTINGS_MODE.md#immediate-manual-exit-owner-requirement).
