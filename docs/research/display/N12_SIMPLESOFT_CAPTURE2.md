# SimpleSoft capture 2 (2026-12-22)

Owner file SIMPLE SOFT2.csv, recorded while describing menu and switching BC. 13961 frames, 82.693704 s host timestamps, 125 kbps, 20 IDs, contiguous sequence. No device timestamps or error counters. All times relative to first frame.

|28F payload|Count|
|---|---:|
|80 00 00 00 A0 00 00 00|67|
|80 00 00 00 20 00 00 00|314|
|80 00 00 00 28 00 00 10|28|
|80 00 00 00 30 00 00 08|17|

290 text Settings begins 9.204345, blank 19.564044, Settings again 23.158479. 28F A0->20 at 9.554462 and 23.624733, 20->A0 at 19.561166. 291 always 87 20 20 20 20 20 00 00; 292 always 00 00 00 00 20 00 00 00. Each of 28F/290/291/292 426 frames, median intervals 211.976/211.522/210.806/211.130 ms. 295 and 2A0 each 414 frames.

CLOCK at 32.228458 through 34.141614 (10 frames), neutral 34.275208; 401 changes 04->0D at 33.788317. SET at 40.588869 and 43.682629 (2 frames each), feedback 09 then 0D. CLOCK at 45.892553, 57.140911, 60.885590, 74.059326. 401 changes 0D->08 at 60.908722. SET series 64.943431,66.519165,67.520282,68.797389,69.900306,70.912221,71.863345. Feedback 08/0C with transient 28/2C. 401 counts 04:1093,08:498,09:443,0D:433,0C:181,28:14,2C:15; median 31.6465 ms.

Candidate Raise policy: replicate four observed 28F payloads, preserve menu ownership and release, investigate 291 trailing zeros and 292 byte4. Exact key-to-page mapping and reset not independently timestamped; no proof D7 alone is causal. Host timestamp batching limits timing accuracy. No firmware changes.
