# Рішення щодо 27 незбігів

- docs/research/hardware/N12_GPIO_PINOUT_INVENTORY.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/hardware/RAISE_GPIO_CALL_AUDIT.md: частково перевірено за релевантними рядками.
- docs/research/hardware/RAISE_N12_PCB_PHOTO_AUDIT.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/hardware/RAISE_N32_DFP_AUDIT.md: частково перевірено за релевантними рядками.
- docs/research/hardware/RAISE_N32_FACTORY_ISP_AUDIT.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/hardware/RAISE_POCKET_LINK_BINARY_AUDIT.md: частково перевірено за релевантними рядками.
- docs/research/recovery/DISASSEMBLY.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/recovery/N12_ESP32_ARTIFACT_PROVENANCE.md: прочитано повністю.
- docs/research/recovery/N12_NO_PROGRAMMER_ROUTE.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/recovery/N12_RDP_EVIDENCE_CORRECTION.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/recovery/N12_RDP_VENDOR_REVIEW.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/recovery/N12_RECOVERY_BATCH_STORAGE.md: прочитано повністю.
- docs/research/recovery/N12_REPOSITORY_REAUDIT_20261219.md: прочитано повністю.
- docs/research/recovery/N12_SWD_SESSION_2026-12-19.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/recovery/N12_SWD_SOURCE_REAUDIT_20261219.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/recovery/RAISE_FLASH_LAYOUT_FULL_IMAGE.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/recovery/RAISE_HEADER_FIELDS_RECOVERED.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/recovery/RAISE_HEADER_MASK_VERIFIED.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/recovery/RAISE_HEADER_PARAMETER_SPACE.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/recovery/RAISE_HEADER_THREE_IMAGE_COMPARISON.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/recovery/RAISE_MASK_SCHEDULE_SOLVED.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/recovery/RAISE_PUBLIC_ARCHIVE_AUDIT.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/recovery/RAISE_PUBLIC_FLASH_DUMP_FOLLOWUP.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/recovery/RAISE_PUBLIC_FLASH_DUMP_SEARCH.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/recovery/RAISE_RECOVERY_GATE.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/recovery/RAISE_UPG_CORPUS_SOURCES.md: виключено за тематикою назви; повний текст не прочитано.
- docs/research/recovery/RAISE_UPG_DISCOVERY.md: виключено за тематикою назви; повний текст не прочитано.

## CAN findings
DFP CAN base40006400, MCTRL offset0 reset00010002, MSTS4 reset00000C02, TSTS8 reset1C000000, ESTS18 reset0. SPI1 40013000. Reference register map not silicon proof. GPIO audit candidate calls not verified pin mapping. Pocket Link binary identity not protocol evidence. Reaudit GH USART1 19200 8N1 CAN125k, ADC4/10; no BK wiring proof. Recovery retained batch86B, BSS1232, text8982, event frame232 vs288, seven-message regression full ring, blocked ADC/events, preserved timestamp/payload. No physical latency proof. ESP artifact provenance is SWD only, not CAN capture validation.
Three full, three partial, 21 excluded by title scope; exclusions not semantic review. No new hardware tests.