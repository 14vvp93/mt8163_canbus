# N12 temperature source and qualified CAN overlay

Source: original MZD-RZ-05-0113-N12.upg recovered from archive FW_DUMP job 145308428072. Local clang ARMv7-M/llvm-objdump re-disassembly of decoded blocks 2540..273F and 1540..16BF. Verified prior renderer excerpt SHA-256 e1d0972dfc7600ae1b88885cdfd60dc63d8f01aaf268befc3c28484afa560b94.

## Setpoint exact byte computation

At 263A, MOVS r4,#1. At 2698..269E, r3=UBFX(d[2],3,3). At 26D0..26D6, TST d[3],#0x78 branches to 26F4 (FE) when zero. Otherwise 26DA LSLS r1,r3,#28 sets Z iff the three-bit field is zero. The following AND.W, LSR.W and ADD.W instructions at 26DC..26E8 have no S suffix and preserve Z. BEQ 26EC chooses 26F8 (2*t) when Z=1; otherwise 26EE computes 1+2*t. STRB 26FA writes the low byte to state+6 (200003BA). t=10*(d[1]>>4)+(d[1]&15), with no BCD validation in the stock routine.

The formula is therefore FE when (d[3]&0x78)==0; otherwise (2*t+((d[2]&0x38)!=0)) modulo 256. The prior climate audit left the condition unresolved. This resolves the arithmetic, not physical units or the meaning of every possible encoding.

## Overlay policy

At 148A..14B0, the stock display update chooses A[2] bit7 (derived from d[0] bit1 of 2A0). It sets/clears indicator byte 6 bit1 and invokes 1570 with either ambient argument (2*C2-200) modulo 256 or state+6. C2=((433[5]&3)*64+(433[6]>>2)+40) modulo 256. This is a raw arithmetic path, not a calibrated measurement.

n12_lcd_climate applies the renderer to an explicitly supplied frame snapshot. Caller must provide fresh qualified samples: DLC 4 for 2A0 and, only when AMB selected, DLC 8 for 433. Missing or invalid input leaves the entire snapshot unchanged; no stale AMB fallback. Deliberate conservative policy (not stock restriction): only C2 101..149 accepted for AMB, since zero and negative ambient can collide with raw sentinels or wrap and signed display behavior is unresolved. Setpoint is a raw stock reproduction including invalid BCD, not an assertion of Celsius. No automatic call from n12_lcd_snapshot, no transmission.

Tests: 327680 setpoint input combinations, 65536 ambient overlay combinations, whole-snapshot preservation, missing/invalid samples, power-off sentinel. Cortex-M4 compile wrapper covers overlay. Physical LCD, signed ambient and CAN qualification remain unresolved.
