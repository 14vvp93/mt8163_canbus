# CAN 0x2A0 climate handler and 0x433 numeric consumer

Source MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072, flash base 0x08002780. File offsets throughout. Static analysis only.

## Recovery and verification
Enumerated all 128 permutations of candidate blocks. New local masks (decimal) 0x2580=63 and 0x25C0=100, 0x2600=60. Prior masks 0x2540=49, 0x2640=70, 0x2680=70, 0x26C0=38. Actually assembled all seven 64-byte blocks with clang --target=armv7m-none-eabi, and disassembled with llvm-objdump --triple=thumbv7m-none-eabi --adjust-vma=0x2540. Confirmed exact 64-byte lengths and instruction continuity, conditional branches and balanced function prologue/epilogue. These are coherent local candidates, not globally verified decryption. No central map promotion.

## Buffer mapping
At 0x254C handler receives payload pointer r0. r2=0x200003FC (buffer A), r1=0x20001164 (buffer B). Let d[i] be input bytes. 
- d[0] bit6 maps to A[1] bit7, inversely to B[0] bit5.
- d[0] bit4 maps to A[1] bit2 and B[0] bit3.
- d[0] bit2 maps to A[1] bit0 and B[0] bit6.
- At 0x25BC loads r5 and r3 from literal 0x2704=0x200003FC, subtracts 0x48 from r5 (0x200003B4). Reads r4=[r5+14]=0x200003C2. This is the first numeric field from CAN 0x433, established in RAISE_CAN_433_NUMERIC_TRACE.md. Prior unsuccessful scan for direct readers is superseded: this reader derives the structure base from another literal.
- n=(d[3]>>3)&15. A[2] low nibble = n-1 if n>0, else 0 (preserve upper nibble); B[2] same value.
- d[0] bit1 selects A[2] bit7, and selects temperature source: if set, A[0]=RAM[0x200003C2]; otherwise clear bit7 and A[0]=BCD(d[1]) if n>0, else zero. BCD(x)=10*(x>>4)+(x&15). No validation of BCD digits seen.
- airflow code=((d[2]&5)<<4)|((d[3]>>4)&8). Code 0x10 -> A[1] bits3,4,6 = 0x08 and B[1]=1; 0x18 -> 0x18 and B[1]=2; 0x08 -> 0x10 and B[1]=3; 0x48 -> 0x50 and B[1]=4; 0x40 -> 0x40 and B[1]=5. Unmatched retains fields. A[3]=(d[2]>>3)&7.
- t=BCD(d[1]); B[3]=B[4]=(t>=60 ? t-60 : (d[2]&0x38) ? 2*t+227 : 2*t-30) &255, at 0x26CC and 0x26CE. The latter two branches are modulo-256 2*t-29 and 2*t-30, consistent with half-degree setpoint encoding. t>=60 consistent with Fahrenheit encoding in old Mazda Android decoder. Not physically verified.
- 0x26D0 onward writes another byte at RAM 0x200003BA (base+6); 0xFE sentinel if d[3]&0x78==0. Otherwise computes 2*BCD(d[1]) plus conditional 1 based on condition flags from LSLS of previous value. Exact condition interpretation should be verified with original instruction execution; do not label as independent temperature sensor.

## Implications
A[2] bit7 selects a second temperature source from CAN 0x433, matching the AMB selector concept in Mazda_RaiseDataDecorder (fixed FD climate packets). The actual output packet assembly from A and B remains unverified; this is a strong candidate ambient-temperature path, not proof of actual cabin temperature. B layout matches the prefix of old decoder 0x21: flags, airflow, fan, left/right setpoints. No independent cabin sensor field or speed/RPM demonstrated. The second 0x433 numeric field at 0x200003CD remains unresolved.

## Next
Find transmit callers and buffer copies for A and B, establish exact UART frame(s) and physical temperature scaling; trace 0x200003CD separately. No device testing, unknown command transmission or original firmware changes.
