# Independent LLVM Thumb disassembly
Offline research only. Source sparse_image.json. Eight manually bounded code ranges, excluding literal pools and unknown gaps. Locally executed clang ARMv7-M assembler and llvm-objdump on copied bytes for these ranges; 22 direct BL/B.W edges recovered. Not a complete control-flow graph: conditional and indirect transfers are not included in edge extraction. Byte availability is not proof of a valid destination. Full-image CLI is provided; local run used a subset of segments.

Important correction: vector Reset pointer 0x0800295D means entry file 0x1DC (Thumb). At 0x1DC LDR r0 literal, BLX r0; at 0x1E0 LDR r0 literal, BX r0. The separate startup stack setup is file 0x1C8: LDR.W SP literal, BL 0x264, LDR r0 literal, BX r0. No proof of complete startup execution chain.

Confirmed instruction-level edges (file offsets):
- CAN TX consumer: 0x600 -> 0x2D6A, 0x612 -> 0x2D7A, 0x61C -> 0x246C, 0x626 -> 0x874.
- CAN receive-related prefix: 0x2180 and 0x218E -> 0x1EEC; 0x219C and 0x21A4 -> 0x1E60; 0x21AE -> 0x21D4 (prior FIFO reader); 0x21B8 -> 0x2D04 (prior enqueue helper). At 0x21B2 MOVS r2,#20, consistent with internal frame record size. No confirmed NVIC IRQ number.
- Boot: 0x501C -> 0x64C, preceded by LDR r0 literal and LDR r0,[r0] (prior RAM rate selector 125).
- 0x4C8A helper uses low five bits of encoded interrupt selector as bit index, bits 5..7 choose register offset 0xC,0x10,0x14, then sets or clears mask. Matches USART CR1/CR2/CR3 configuration pattern, not a direct UART RX handler.

CAN software dispatch at 0x540 reads DLC at +10, loads handler pointer, adds +11 to frame pointer and uses BX r2. LLVM confirms instructions. Exact hardware bitrate, unknown blocks, instantaneous speed, RPM, actual cabin temperature still unresolved.

Run: python disassemble_sparse.py sparse_image.json disassembly_ranges.json > disassembly.json
No adapter flashing or modification.
