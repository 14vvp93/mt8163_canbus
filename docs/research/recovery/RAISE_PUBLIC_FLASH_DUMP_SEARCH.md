# Public Flash dump search — Raise N12

2026-12-07. Search scope: RZ-MZD05, MZD-RZ-05, POCKET LINK N12, Raise/RZC CAN box, Chinese manufacturer name 睿志诚, dump/bootloader/bin/备份/烧录 terms in English, Russian and Chinese. No verified full Raise N12 Flash dump retrieved.

| Source | Evidence | Boundary |
|---|---|---|
| [DUDUAUTO](https://forum.dudu-auto.com/d/2967-incorrect-fuel-consumption-values-and-ac-issue/28) | Existing MZD-RZ-05-0113-N12.upg | Application package, not full dump; user reports update stuck at 0/0 on one hardware revision |
| [4PDA](https://4pda.to/forum/index.php?showtopic=938749&st=4120) | Indexed post links [Baidu archive](https://pan.baidu.com/s/1ZBUFc6LrGh1f--lsTO4K4A) of Raise updates | Neither archive contents nor bootloader availability verified; access failed |
| [Hiworld](https://github.com/latonita/hiworld-custom-canbox) | Documented N32L406 bootloader dump and app rebuild | Different vendor and boot protocol; not a Raise recovery image |
| [smartgauges](https://github.com/smartgauges/canbox) | Alternative C firmware and binary files | Not verified stock Raise dumps; protocol emulation does not prove hardware compatibility |
| [JUCETIZE](https://jucetize.weebly.com/ossuret-vw-9-ac8227.html) | Another Pocket Link marked ARM CAN decoder, five service holes, downloadable IAP updates | Different model, no proof of N12 silicon identity or full Flash contents |

Next leads: inspect Baidu archive when accessible, ask manufacturer or DUDUAUTO for factory programming/recovery BIN or HEX including bootloader and exact board revision, search alternative Raise N12 models rather than Mazda only. A candidate full dump needs base address, size, vector-table validation, MCU compatibility, provenance and comparison against known application. Do not flash a foreign image. No hardware operations performed.
