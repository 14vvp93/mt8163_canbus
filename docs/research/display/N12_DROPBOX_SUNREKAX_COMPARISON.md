# Sunrekax Dropbox source comparison (2026-12-22)

Scope: source and protocol only; no schematic or binary reverse engineering, no runtime changes.

Sources: Dropbox TEMP/Arduino Nano/Прошивка/CAN_TestMAZDA---stable4-2-181219a.zip and 181221a.zip; TEMP/MAZDA_FREE_TEST1/Прошивка/MAZDA_FREE_TEST1.ino; TEMP/STM32F103/Прошивка/2019–2021 source variants and 2023 archive; TEMP/STM32F103/CANBUS MAZDA V2.0/Прошивка/2021 source variant. Author comments are not independent vehicle validation.

| Source | 28F idle | INFO | CLOCK | INFO2 |
|---|---|---|---|---|
| Nano 2018 both archives | 80 00 00 00 A0 00 00 00 | 80 00 00 00 A8 00 00 00 | 80 00 00 00 B0 00 00 00 | 81 00 00 00 A8 00 00 00 |
| FREE | 80 00 00 00 A0 00 00 00 | A0 00 00 00 A8 00 00 00 | C0 00 00 00 B0 00 00 00 | not established |
| STM32 2019/2020 | 80 10 00 00 A0 00 00 00 | A0 20 00 00 A8 00 00 00 | C0 20 00 00 B0 00 00 00 | 81 00 00 00 A8 00 00 00 |
| STM32 2021+ | 80 10 00 00 A0 00 00 00 | A0 20 00 00 A8 00 00 00 | C0 20 00 00 B0 00 00 00 | 81 10 00 00 A8 00 00 00 |

STM32 2021+ idle D1 varies 10 normal, 20 BC menu, 00 speed menu. All source variants use 125 kbps and elapsed >250 ms; Nano and STM32 send 28F then 290/291, FREE sends 290/291 then 28F. Text headers C0/87. No separate DIS activation command identified. No local 401 gate in the reviewed send functions. Nano uses A6, STM32 PA2 ADC; do not infer Raise pin mapping. UART FD 05 26 40 00 6B -> INFO, 80 00 AB -> INFO2, 20 00 4B -> CLOCK, 00 00 2B -> release. This is not Raise UART equivalence.

## Existing evidence / avoid repetition
- [AVR](../../../research/avr/ANALYSIS.md): FREE-like values already reconstructed; 06 02 80 produced MD IN; long 06 00 80 rounded clock. Do not repeat.
- [SimpleSoft capture 2](N12_SIMPLESOFT_CAPTURE2.md): 28F observed A0/20 idle, 28 with D7=10, 30 with D7=08. A0->20 on Settings entry; no A8 in this capture. Exact BC gesture association not established. 291 trailing 00 00; 292 D4=20. ~212 ms median host timestamps.
- [Cold start](N12_MARKED_COLD_START.md): Raise ~108 ms vs SimpleSoft ~215 ms; grouping candidate failed; 50C only in SimpleSoft. Sender attribution and causal role unknown.
- [Bench](N12_SIMPLESOFT_BENCH.md): CI passed, 292/295 remain stock, physical equivalence not established.
- [50C trial](N12_50C_TRIAL.md): isolated 620-tick candidate, physical outcome not recorded in this document.
- [Stock gate](RAISE_INFO_MODE_CONTROL.md): 401 presence enables INFO bit writer; receiving 401 with D0=00 is not proof of BC mode.

## Conclusions
D4 bit 7 is not established as a universal DIS enable: SimpleSoft clears it in Settings. D4 bit 3 alone is insufficient evidence of successful page switching. Source timing and frame grouping differ from Raise, but grouping has already been tried. Nano's unchanged D0 is closer to SimpleSoft than AVR/STM32 icon changes. Prioritize checking exact deployed trial and physical outcome of 50C, then compare complete menu-state transitions and 401 responses; do not combine unverified changes. No claim of novel untested variant until full trial history checked. No raw capture reanalysis in this batch; comparison uses existing repository capture summaries.
