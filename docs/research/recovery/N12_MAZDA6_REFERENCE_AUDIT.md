# Mazda6 RZ-MZD05 reference audit

Source: https://github.com/razziedazzel/mazda6-canbox-firmware/tree/17233a1e073b1f7e9e05caedfaeb0fd2ec31d441
Target baseline: 76b1f90c63a791ac1dcc52ef096321cdf65c20f0. Date: 2026-12-20.
Scope: source tree inventory and static review of README, four documentation files, stock backup metadata, core application/ADC/CAN/UART/TPMS code, board driver, boot control/core, Makefile and Android display/clock examples. Remaining tools, test bodies, vendor SDK and binary contents not independently audited or executed in this pass. No physical validation.

## Hardware and stock evidence
HARDWARE.md and stock-backup/README.md report N32G432 LQFP48, DBG_ID 0x31244317, DPIDR 0x2BA01477, 128 KiB flash, 32 KiB SRAM, 24 MHz HSE, stock PLL 36 MHz, APB1 18 MHz/APB2 2.25 MHz. Stock IAP 10 KiB, application 21788 bytes at 0x08002800. Stock UART USART1 PA9/PA10 AF4 19200 8N1; CAN PA11/PA12 AF1 125 kbit/s; PA3 ADC4 and PB1 ADC10. Stock outputs high PA2/4/6 PB13 PC13, low PB0/12; SPI1 PA5/7 purpose unknown. Do not reinitialize stock peripherals in our patch. Author's switched-power behavior and wiring are GH-specific, not proof for BK.
SWD pads 1 NRST, 2 SWDIO, 3 GND, 4 SWCLK, 5 3V3 (square, leave disconnected with external power). Verify board revision. Author reports DMA backup under RDP1, two identical reads; our V0112 backup remains authoritative for owner recovery. HSI required for flash operations, 2 KiB pages, 32-bit writes, hardware reset/power cycle clears stale instruction cache. RDP unlock erases flash; do not perform it now.
Published SHA256 (not independently recomputed):
- V0113 app: 3d6d2f68e81bf8030ec029109cd9898067788e464104fdc34c8c4ca9ca8b0101
- IAP: 8857c668574ec68f1119850e5e3514eb5727a54f7f114fb7793fa81abf52dd50
- Full V0113: 7bcba9bae9c3d0adfd806d4c6a104c510f9179e56b891ad8d7e08fcd4e92bc0a
Compare against our existing baseline in future CI; never substitute GH full dump for owner V0112.

## CAN candidates (GH evidence only)
src/core/mazda.c, docs/PROTOCOL.md:
- 0x423 DLC >=5: b0 speed raw (do not assume scaling), b2:b3 big endian RPM*4, b4 coolant+40.
- 0x39E DLC >=3: b2 & 0x80 reverse.
- 0x290: C0 + first seven text bytes; 0x291: 87 + remaining five + 20 20.
- 0x292: 00 00 00 00 20 00 00 00.
- 0x28F: idle 80 00 00 00 00 00 00 00; clock b4=10 and b7=04, hour b7=10, minute b7=08. GH 0x401 b0=04 acknowledges clock step, not proof of INFO delivery.
- Burst 290/291/292/28F every 100 ms, 20 ms spacing. Preserve stock scheduling. Text snapshot across halves, overlay expiry and base text restoration are useful patterns. ASCII, DF degree, 1C..1F arrows. Verify BK display width and stock behavior.
- 28F icons: b0 01 AF,02 RDM,04 RPT,10 ST,40 DISC IN; b1 10 AUTO-M,20 TP,40 TA,80 PTY; b3 20 colon; b4 01 phone,02 self-test (never set); b7 20 CAT,40 music. No arbitrary bit override in our production interface.
- TPMS 720/728 read-only UDS 22, DIDs 2A05..08 pressure raw/5 psi, 2A0A..0D temperature raw-50; raw zero unknown. 250 ms steps, 200 ms timeout, nominal 10 s sweep, 30 s foreign tester backoff. Code gates on fresh 423, not actual nonzero RPM. Do not add active polling to BK without evidence and explicit scope.
- Doors, trunk, climate, outside temperature, handbrake, seatbelts, fuel and BK INFO are not resolved by this GH source.

## Steering
src/core/swc.c/h and src/board/board.c: stock ADC read routine cited at 0x080037B4; verify against our disassembly. GH uses min of two ADC channels, measured ~991 ohm pullup, 12-bit thresholds 100/336/716/1200/1781/2435/3128; below 100 fault, >=3128 released. Three stable samples at 5 ms, delta <=80. Volume repeat 400/150/100 ms, fast after 1500 ms. MODE/Mute hold 800 ms, tap on release. GH key codes 11 MODE,12 seek down,13 seek up,14 vol+,15 vol-,16 mute,00 release. Thresholds and min-channel policy not verified on BK. Preserve approved long MODE toggle, short NEXT step, long PREV reset, other INFO gestures ignored. No change to autonomous INFO.

## UART and Android
src/core/raise.c: FC box->radio, FD radio->box (stock also sends FD); LEN includes LEN/CMD/SUM, total LEN+1, checksum sum of LEN/CMD/data mod 256. Resync on invalid length/checksum. Stock 12 key, 40 heartbeat every 6 s, 07 display text, 06 clock buttons, 85 time push. GH custom 31 types 01 engine,02 pressure,03 temperature,04 status,05 gesture,06 boot event; subcommands 01 overlay,02 repeat,03 welcome,04 volume arrows,05 bit override,0F boot. Do not assume command namespace compatible with BK v1. GH engine report 1 s, status 10 s, freshness 1 s; our 100 ms session telemetry remains unchanged.
Flyaudio example binds com.flyaudio.carservice action flyaudio.intent.action.CAR_DATA_SERVICE; descriptor com.flyaudio.carserviceinterface.ICarServiceInterface; transactions 9 send char[],5 register,6 unregister; callback descriptor ICarDataCallback (same package), transaction 1. Multiple frames per callback. Use as architectural reference only; MT8163 vendor service must be independently identified. Avoid direct serial contention. ClockSync uses manual calibration because GH display time cannot be read; 200 ms press +400 ms gap; no automatic claim of accurate clock after lost commands.

## Boot and testing
Custom GH bootloader differs fundamentally: 8 KiB, app 0x08002000, record 0x0800F000, settings 0x0800F800, RAM handshake 0x20007FF0. CRC32 page and image checks, vector validation, record written last, 3 failed boots, 10 s confirmation, MODE held escape. These are design/test ideas, not stock UPG compatibility. Keep stock IAP and application base 0x08002800. No flash changes.
Makefile builds portable core and boot tests with optional ASan/UBSan; OTA simulator tests clean/lossy serial, Java OTA target depends on external files absent from tree. Not run in this audit.
Code-review cautions: board UART TX can enqueue partial frame on overflow; app clock pulse counter increments even if CAN mailbox rejected frame; do not copy either behavior (our acceptance-aware INFO and atomic queue policy take precedence). app.c accesses d[0] for command 31 even with empty payload in one branch; guard payload length. TPMS marks outstanding before enqueue success; avoid this pattern. Text burst may restart after first half already sent, so snapshot is not proof of atomic on-wire delivery. Binder example needs lifecycle and failure handling before reuse.

## Prioritized follow-up
1. Compare published V0113 hashes, ADC routine and register snapshot against existing stock evidence via GitHub Actions.
2. Replay 423/39E against BK captures; validate scaling and freshness; no new CAN TX.
3. Compare stock LCD frames and 07 handling; implement only after BK evidence, preserve original burst and enforce whitelisted overlay.
4. Verify MT8163 transport and command namespace independently.
5. Keep recovery gate and NOT FLASHABLE profile. No physical flashing, no bootloader replacement.
License: author code MIT, Nations SDK separate license, stock images restoration-only per upstream README. No code or binaries copied.
