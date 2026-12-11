# Full image analysis: verified first successful run

Run 48864178385, artifact 16563747887, source commit 17ff685b82e498743a4e8d849d56b2d77f21d379. Offline regression #26 also passed. First run failed because expected callback count was wrong; corrected to 39, all nine tables verified. SHA256 original verified by runner; Capstone 5.0.3 decoded 7789 candidate instruction offsets without decoder errors. 440 call contexts, 829 unresolved memory contexts. These are not semantic coverage metrics.

## Display and climate evidence

| Watched range | Resolved access contexts | Writer entry candidates |
|---|---:|---|
| aux | 0 | none resolved |
| ambient | 3 | 2808 |
| second433 | 1 | 2808 |
| climate | 35 | 0ff4, 254c |
| canLCD | 80 | 2e0c, 2e60, 2f6c, 2ff4 |
| spi | 198 | 12ac, 1390, 1570, 16b8, 176c, 1900, 1c00, 1c7c, 2f6c |
| settings | 70 | 30c0 |

Ambient C2 has producer 283A (CAN433) and readers 149E (SPI renderer), 25C8 (CAN2A0 climate staging). CD has producer 283E, no resolved reader. UART83 entry 30C0 has 70 resolved accesses in settings region; no resolved CAN LCD accesses. CAN LCD range resolved writers are UART00/06/07/26; the known 47B4 key callback is missing from this automatic result because predicated/derived addresses were not propagated. This is a concrete false negative, so do not claim closure. Aux has no resolved accesses despite known SPI pointer argument 1D70. Region counts include contexts, not distinct instructions; loop iterations are not exhaustively enumerated. Physical display routing remains unverified.

## Next automated pass

Expand call-context propagation using known pointer arguments and register-preserving helpers; distinguish direct references from contextual ones and record memory access widths and peripheral ranges. Fix output so auxiliary pointer passed to SPI is visible; ensure known 47B4 accesses are present before claiming coverage. The next workflow includes broader RAM and MMIO watch ranges, call-argument report, per-entry unresolved counts, and targeted instruction listings so subsequent review does not need repeated raw-log recovery. No installation or runtime changes.

Machine-readable resolved reference snapshot retained alongside this report.
