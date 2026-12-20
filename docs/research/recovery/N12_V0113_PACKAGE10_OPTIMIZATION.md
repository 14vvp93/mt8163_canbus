# Package 10 — optimized V0113 baseline

Commit 527c93e: integration run [50658156349](https://github.com/14vvp93/mt8163_canbus/actions/runs/50658156349) and offline regression 50658156364 passed. Active linked flash 4828/6144 bytes, BSS 228/2048 bytes; reserve 1316 and 1820 bytes respectively (not a stack budget). Previous package 9 flash 5612 bytes. ARM EABI memcpy helper added in a1a1310. Host regression and linked placement/codec checks do not prove target execution equivalence.

Run 50657536201 verified full dump and published IAP/application partition SHA256. At 080037B4 and 080037BA stock loads ADC channels 4 and 10 before calls to 08006574; no inference of BK resistor thresholds.

Commit a6867db removes duplicate size experiment and aligns selected stack inventory compiler flags with the optimized profile. Linked disassembly is generated for inspection. New CI pending. Selected frame sums are not a complete call graph, stock stack or interrupt nesting bound.

## LCD integration boundary

Reuse existing evidence in ../display/N12_CAN_LCD_TEMPLATES.md, ../display/RAISE_DISPLAY_UART_HOST_HOOK.md and ../display/N12_BK_LCD_TEXT_OWNERSHIP.md. Stock UART07 accepts 12 ASCII characters and space padding; existing stock writer updates CAN text and SPI/saved text. Prefer the stock writer over adding independent CAN traffic. Preserve 28F INFO, 292, climate and stock scheduling. A future explicit overlay must restore the current stock base, not a stale snapshot, and prevent mixed 290/291 halves. Do not allocate a new command until collision and ownership checks pass. No new LCD target implementation or physical transmission in this checkpoint.

Deployment remains blocked pending owner V0112 physical recovery, complete stack/RAM qualification and loader/vehicle verification. No exported installation images.
