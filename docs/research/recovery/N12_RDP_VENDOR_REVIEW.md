# N32G432 RDP vendor review

2026-12-19. Installed probe version v9 confirmed by user; no repeat hardware tests or probe update requested.

Vendor N32G43x User Manual V2.5.0, section 2.2.1.9, printed pages 15–16: https://nsing.com.sg/uploads/Microcontrollers/N32G432xx_V2.5.0/3-User_Manual/EN_UM_N32G43x_Series_User_Manual_V2.5.0.pdf

L1 prohibits direct debug Flash access and SRAM-boot Flash access including DMA. SRAM access and execution remain available. L1 to L0 transition automatically erases main Flash. These restrictions explain the previously observed FAULT; no new hardware measurement was performed.

Existing N12_STOCK_IAP_REVERSE.md documents a SHA-pinned third-party 131072-byte full backup, 10240-byte IAP and 21788-byte V0113 application. This is not a backup of our installed V0112 unit. Existing IAP audit establishes download/program paths but does not establish a supported full readback command. Do not assume absence of such a command until complete protocol review. Host selector mismatch and failure paths remain unresolved.

Next: review supported vendor backup/export facilities and remaining documented IAP protocol, seek exact V0112 original and matching recovery documentation. No erase, protection change, active target writes or firmware installation. No SRAM reanalysis or new binary audit performed in this checkpoint.
