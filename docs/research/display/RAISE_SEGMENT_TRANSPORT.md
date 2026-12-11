# Raise segment buffer consumer and GPIO transport

Source: MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072, source SHA256 263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074. Flash base 0x08002780. All code addresses are file offsets. Offline static analysis.

## Selector and buffer arguments

Scanned all 128 transforms using the repository recover.mjs permutation. Both buffer literals occur together at 0x1D78/0x1D7C. Independently disassembled candidate blocks using clang ARMv7-M and llvm-objdump. Block 0x1D00 mask 38, 0x1D40 mask 15 (decimal). Mask 11 also yields both literals, but gives inconsistent branches and no matching return, so is rejected.

The selector in r0 at 0x1D02 is a transport scheduling selector, not the five-mode INFO counter. Branches at 0x1D08–0x1D2A group values:
- 2,5,8 -> 0x1D46 loads RAM 0x2000113A and r2=0x80.
- 3,6,9 -> 0x1D5A loads RAM 0x20001156 and r2=0x90.
- 4,7,10 -> 0x1D64 loads RAM 0x20001148, r2=0, r0=2.
- All three branches pass the original r1=14 on the stack and r1=4 in the register to BL 0x41A4 at 0x1D54. The first two branches set r0=0 at 0x1D50; the third bypasses that instruction.
- Selector 1 takes a separate path through 0x1D36. Values >10 reset a word at [r2+8]; exact scheduling caller and timing not traced.

The three RAM bases 0x2000113A, 0x20001148 and 0x20001156 are exactly 14 bytes apart.

## Transport callee

Block 0x4180 mask 75: function entry 0x41A4 PUSH.W {r4,r5,r6,r7,r8,r9,r10,lr}; 0x41A8 loads r7 from literal 0x42A4. 0x41AA–0x41B0 preserve r1 in r4, r0 in r5, r3 in r6 and r2 in r9. 0x41B6 loads fifth argument into r8 from [sp,#32]. 0x41BA calls 0x187C with r0=r7 and r1=0x40.

Block 0x4240 mask 7: 0x4252 initializes r4=0, 0x425E LDRB r0,[r6,r4], 0x4260 BL 0x4170, 0x4266 BL 0x3634 with r0=20, 0x426E BL 0x3D16 with r1=0x40, 0x4274 BL 0x3634 with r0=40, 0x4278 increments r4, 0x427C compares against r8, 0x427E loops back to 0x4256 while below length.
Block 0x4280 mask 101: matching register restore at 0x4298; literal 0x42A4 is 0x40010800 (STM32 GPIOA). Calls in the tail pass masks 0x10, 0x04 and 0x40 to 0x3D16; exact pin electrical roles not yet established. The code uses GPIO-related arguments and a byte loop, rather than directly queuing a bxCAN frame. The intervening blocks 0x41C0 and 0x4200 remain unresolved, so the particular path through the byte loop for each selector is not proven.

## Result and next work

A static cross-reference now connects the INFO segment buffer and the other digit buffer to a shared GPIO-oriented transport routine. This does not prove the physical destination, display-controller chip, signal timing, or that the original Mazda screen is directly connected to these pins; do not infer those from the literal alone. Next reconstruct 0x41C0/0x4200, trace 0x4170, 0x187C and 0x3D16 to peripheral registers, and identify the selector caller. Android UART 0x85 sender is still pending. No firmware modifications, recovery-map promotions, vehicle traffic, or hardware tests. Candidate masks remain locally evidenced, not globally authenticated.
