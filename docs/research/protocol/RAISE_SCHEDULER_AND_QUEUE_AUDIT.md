# Scheduler, CAN queue and hardware timer audit

Source: MZD-RZ-05-0113-N12.upg, original Actions job 145308428072. Decoded with current whole_image_codec.mjs. Reopened CAN filter/RX and UART driver reports. Actual local LLVM disassembly of excerpts 0x4E70..0x50EB, 0x560..0x5BB, 0x64C..0x873, 0xA30..0xAC7 and 0x48C4..0x49B7. All offsets are file offsets. No modification of firmware.

## Scheduler

0x533C startup masks interrupts, delays, calls 0x3D20 and 0x4FE4, enables interrupts, loops through 0x4EE4. Main dispatcher 0x4EE4 checks/clears periodic bits at RAM 0x200000EB and 0x200000EA; calls existing handlers at 0x1050, 0x1128, 0x101C, 0x1114, 0xFF4, 0x10D4, 0x1110, 0x105C conditionally. Conditional extra UART TX opportunity at 0x4F32. Unconditional sequence 0x4F90 CAN RX consumer 0x560, 0x4F96 CAN TX consumer 0x5FC, 0x4F9A UART RX consumer 0xDD0, 0x4FA0 UART selector 0xAC8, 0x4FA8 tail call 0x1858 for display-related processing. No RTOS task separation established. Events are flags, not queued counts: repeated timer events may coalesce while foreground processing is blocked.

## Queues

At 0x806 MOV.W r4,#0x200 establishes capacity 512; 0x842 and 0x84E pass r4 as r2 to queue initializer 0x2CF8. CAN RX descriptor 0x20000810, backing 0x20000828; CAN TX descriptor 0x2000081C, backing 0x20000A28. Both capacities 512 bytes, each 20-byte record plus 1-byte length prefix. At most floor(511/21)=24 full records with empty-slot convention. UART RX 512, UART TX 256 (prior report); combined backing capacity 1792 bytes. RX IRQ 0x2178 reads mailbox, then enqueues 20 bytes. No additional observation work in interrupt recommended. CAN RX foreground stack record confirmed at 0x560, with DLC zero padding and one dispatch per call at 0x5A6.

## Timer and periodic flags

Vector 46 (external IRQ30) targets file 0x48C8. The handler checks/clears timer update flag on peripheral 0x40000800 (TIM4 in matching N32 SDK). Sets bit7 at 0x200000EB every invocation. Eight independent halfword counters at 0x200000F8..0x20000107 set bits 0..7 of 0x200000EA at thresholds 2,5,10,50,100,200,500,1000 respectively and reset each counter on threshold. The final counter additionally sets bit7 of 0x200000EB. Thus there are eight divided events plus base event; not nine independent divided counters. 0xA30 configures timer structure with halfwords 359 and 99 at +0 and +4; these are candidate prescaler/period values (product of incremented values = 36000 timer clock cycles). Exact tick period depends on clock tree; do not label thresholds milliseconds until verified. A 1ms base would correspond to 36MHz timer clock. SysTick vector targets BX LR at 0x4820.

## Extension constraints and next checks

Keep all stock tasks and scheduling order. Prior candidate passive observation at CAN consumer before original dispatch is useful for cached signals, but no actual patch selected. Additional UART reporting must be bounded, low priority and outside IRQ. A 200-tick interval would be 5Hz only if base tick is 1ms. Existing UART 19200 8N1 and 256-byte TX queue; reserve capacity and discard optional telemetry rather than blocking or replacing stock frames. Do not infer physical MS-CAN signal availability or decoder compatibility from internal raw records. Need confirm clock tree, actual CAN filter/runtime bus captures and stock UART traffic. Flash reserve and bootloader validation are not established. No modified executable or vehicle traffic. No changes to MT8163 Tools.
