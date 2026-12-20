# V0113 bench acceptance checklist
Candidate remains NOT FLASHABLE. Integration run 50664300552 passed; 49 linked symbols, 187 SP-related instructions, one self-consistent UPG header. Selected C frame sums: UART 144 bytes, key callback 32, key TX 48; CAN path unresolved. These are not worst-case bounds. Flash 4828/6144, BSS 228/2048.
## Before any write
- Preserve both matching owner V0112 full reads and verify their SHA256 and 131072-byte length. Never substitute the reference V0113 dump.
- Confirm stable bench power, SWD identification and a repeatable recovery procedure without destructive unlock. Do not erase RDP-protected flash merely to test access.
- Resolve stock call/IRQ stack bounds or obtain qualified bench instrumentation before release. No physical recovery claim from simulations.
## Once recovery and stack gates are satisfied
- Generate an explicitly authorized UPG from the pinned candidate, record source commit and image/payload/UPG hashes; independently decode and compare before use.
- Use stock update mechanism on bench, verify restart and stock functions first, then centered Mazda and preserved Welcome.
- Verify MODE hold enters/exits INFO, short NEXT cycles, long PREV resets; short PREV and long NEXT ignored in INFO. Outside INFO retain media behavior.
- Verify stock UART priority, START/KEEPALIVE/STOP, stale groups, link loss, restart and autonomous INFO without head unit.
- Stop on unexpected behavior; use verified recovery procedure. No road testing until bench acceptance.
Android development paused. No installation artifact exported.
