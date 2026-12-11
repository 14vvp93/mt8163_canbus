# Flash layout from full decoded MZD05 image

Reopened original Actions dump job 145308428072 and current recover.mjs / whole_image_codec.mjs, decoded all 21916 bytes. Reopened previous capability, MCU, CAN RX and speed/RPM reports. All findings offline.

## Verified bounds

- File offset 0x80 -> flash 0x08002800.
- Payload size 21788 (0x551C); exclusive end 0x08007D1C.
- Startup scatter-load table at file 0x53C8..0x53E7 contains words:
  08007B68 20000000 000005F4 08002A08
  08007D1C 200005F4 000020B4 08007600
- The first destination spans 1524 bytes of initialized RAM, consistent with the existing compressed-data recovery routine. Second entry is consistent with zero initialization of 0x20B4 bytes. End 0x200026A8 equals initial SP in vector table. This does not establish actual physical SRAM limit.
- The exclusive image end 0x08007D1C is also present in the second scatter entry, independently corroborating file length and mapping.

## Higher flash references

Aligned 32-bit scan for values between image end and 0x08080000:
0801F800 at file 0xF98, 0x3D5C
0801F000 at 0x37A0
0801EFC0 at 0x3838
08007D1C at 0x53D8
0804F021 at 0x1918 and 08011A08 at 0x555C (not validated as actual addresses; may be data/coincidence).

The first three high flash addresses appear as literals near routines, unlike arbitrary scan matches. At 0x3792 the Thumb LDR uses literal 0x37A0; at 0x37DE the LDR uses 0x3838. The latter routine includes comparison and word accesses consistent with persistent settings handling, but the exact structure, erase boundaries and lifetime remain to be traced. Previous report already identified 0x0801F800 as marker candidate.

Numerical gap from exclusive image end to 0x0801EFC0 is 94884 bytes (~92.66 KiB). Under a hypothetical 2KiB erase page size, the page-aligned interval 0x08008000..0x0801E800 is 92160 bytes (90 KiB). This is an address-space budget, NOT confirmed free flash, confirmed erase size, or permission to append code. Exact silicon, loader write range, other reserved sectors, and contents beyond supplied UPG remain unknown.

## Extension design decision

Retain all existing CAN dispatch entries; candidate passive observation point is consumer before its call to original dispatcher (file 0x5A6). Use allow-listed frames and bounded UART reporting, not CAN transmission or unrestricted raw streaming. Existing 19200 8N1 link has theoretical 1920 bytes/s total capacity, and stock traffic needs reservation. Actual signal IDs/scaling and available bus traffic need capture. No extra ESP32 design assumed. No physical hardware change, no patch or modified firmware emitted, no flashing. Further trace persistent-storage calls and UART queue budget before selecting a code location.
