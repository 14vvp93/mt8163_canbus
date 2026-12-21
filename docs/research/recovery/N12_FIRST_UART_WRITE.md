# First physical N12 UART update

Owner field report, 2026-12-21. Updater commit 015956fa3c7275d47386120eb6d18011b8a3e130, resume mode. Candidate V0113-BK-BENCH.upg, 27484 bytes, owner-reported SHA256 a41c19addb93834a1bc17eba999416c78e10eebad8cd634ad83d4dda07a21f14.

Initial attempt without host ACK stalled at offset 128, error 84 01 00 00 00. Loader remained responsive at 38400 with repeated 2e 69 05 01 5e 6a ea 87 57. Stock parser confirms host FF on valid frame, F0 on invalid checksum. Updated host sent ACK and resumed.

Final screenshot: offset 27456, final request 2e 69 05 02 1c 00 6b 40 c8, progress 2e 69 02 83 64 ad, success 2e 69 01 85 10, host FF. Host reported full coverage and loader success. Physical flash readback, application boot, stock behavior, BK extension and SWD recovery remain unverified. No production deployment approval.
