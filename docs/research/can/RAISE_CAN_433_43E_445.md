# CAN 0x433, 0x43E and 0x445 handlers
Source: MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072. Flash base 0x08002780. All code offsets are file offsets. Selected candidate blocks were independently disassembled locally with LLVM Thumb ARMv7-M. Instruction semantics and literal destinations below are supported by those listings; selected masks remain candidates, not cryptographic proof.

## CAN 0x43E (0x2860..0x28E8)
At 0x2864, literal at 0x28EC = 0x2000044E. R0 is input data pointer. The handler updates bits of first byte in this RAM buffer (other bits preserved):
| Input | Output bit |
|---|---|
| data[4] bit 4 | 7 |
| data[4] bit 5 | 6 |
| data[4] bit 2 | 5 |
| data[4] bit 3 | 4 |
| data[4] bit 0 OR data[5] bit 7 | 3 |
| data[4] bit 1 | 2 |
At 0x28E2..0x28E6 also mirrors byte into RAM 0x200003DF (0x2000044E - 0x70 + 1).
RAM 0x2000044E is the previously recovered UART 0x40 source. This establishes the CAN-to-door/status-bit mapping. Physical door identities rely on previously identified UART decoder mapping, not verified by live vehicle capture.

## CAN 0x445 (0x28F0..0x29EC)
Two six-byte payloads, each independently compared with its previous value (helper 0x1248), copied on change (0x1266), and passed to UART sender 0xDFC.
Payload 0x33 at 0x2000042A:
[0,0, f((data[1]>>5)&3), f((data[0]>>3)&7), f((data[0]>>3)&7), f(data[0]&3)]
Payload 0x32 at 0x2000041E:
[0,0, f((data[2]>>4)&3), f((data[1]>>2)&7), f((data[1]>>2)&7), f(((data[1]&1)<<1)+(data[2]>>7))]
where f(x) is x-1 for nonzero x, or 0xFF for zero. Candidate masks 0x2900 and 0x2980 produce duplicated middle channels; this may be intentional but must not be assumed correct without further evidence. Packet IDs 0x32 and 0x33 were previously identified as radar data. This firmware path is not instantaneous speed or RPM.

## CAN 0x433 (0x2808..0x2856)
Sets RAM 0x200003D0=1. Updates high nibble of UART 0x40 buffer at RAM 0x2000044E from data[0] high nibble, preserving low nibble. At 0x2824..0x283E derives two numeric bytes from data[5] and data[6]:
RAM 0x200003C2 = (64*data[5]+(data[6]>>2)+40) & 255.
RAM 0x200003CD = (64*data[5]+2*(data[6]>>2)-40) & 255.
At 0x2840..0x2854 copies data[3] bit 1 to RAM 0x200000EB bit 2. Arithmetic suggests encoded numerical data, but its physical meaning and downstream UART route are not established in this pass. Do not label either byte actual cabin temperature.

## Reproducibility
Block choices (hex file offsets, decimal masks): 2800:44, 2840:27, 2880:30, 28C0:27, 2900:35, 2940:90, 2980:44, 29C0:75. Six of these were absent from the prior candidate map (2800,2840,2880,28C0,2900,2980). The central map is not regenerated; these are separate candidate findings. No original firmware modifications or vehicle tests.
