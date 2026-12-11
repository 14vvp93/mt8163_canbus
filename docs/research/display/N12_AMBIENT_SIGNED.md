# Signed AMB and logical minus segment

Source: MZD-RZ-05-0113-N12.upg, FW_DUMP job 145308428072. Freshly reconstructed 21916 bytes from archive; decoded relevant blocks with popcount/permutation. Actual clang ARMv7-M and llvm-objdump disassembly locally in this batch. SHA256 of decoded 1480..1517 = 935d1aeb07d397088cfabd972a8bf32b85f92b5d62baf3403cc6f2da199cd677; 1570..16B7 = e1d0972dfc7600ae1b88885cdfd60dc63d8f01aaf268befc3c28484afa560b94. Full original file digest not recomputed.

## Stock failure mode in the recovered SPI path

148A LSLS r1,r12,#24 selects AMB from A[2].7. 149E LDRB r0,[r0,#14]; 14A0 LSLS #1; 14A2 SUBS #200; 14A4 UXTB; 14B0 BL 1570. Thus C2 unsigned byte converted to (2*C2-200) modulo 256, not signed magnitude. 1576/1586/158A compare FE,00,FF; normal branch 1590 UDIV by 20, 1594 LSRS #1, no signed handling. Other direct call found at 154E has immediate FE before BL, not a negative conversion. Under Celsius hypothesis C2-100: -20 -> D8, -10 -> EC, -1 -> FE, zero -> 00, +20 -> 28. The even-byte ambient path never produces FF. This is a proven arithmetic collision in this specific SPI branch, not proof the physical Mazda factory screen has this defect: its CAN path and the local SPI destination may differ.

## Middle segment

Digit 8 = 7F, digit 0 = 3F; XOR 40 is the middle segment for conventional seven-segment geometry. Independently recovered standalone glyph selector 10 also produces 40. At 1604 LSR #6, 160C BFI bit0, 168C STRB [segment base+3] establishes first temperature slot middle segment = 2000114B bit0. 163C/163E map second slot to same byte bit2; 167E/1688 map third to bit1. This is the logical sign glyph, not a confirmed physical dedicated minus annunciator. Stock ordinary 1580 always clears indicator[6].3; 15BE sets .4 and 15B8 sets indicator[13].1. Sentinels clear both .3/.4 and .1. Do not assert that any of these is the dedicated minus or decimal dot without hardware evidence.

## Separate candidate implementation

n12_ambient_candidate_c returns signed C2-100 in int16_t, preserving exact stock byte wrap; units and validity limits remain candidates. n12_ambient_signed_candidate is explicit opt-in with separate qualified flag and layout. Decimal layout supports -9..+49 incl numeric zero, sign in first glyph for negatives, units in second and 0 in third; ordinary annunciators unchanged from positive renderer. Integer layout supports -40..+49 as sign/blank, tens/blank, units; uses sentinel-like cleared numeric annunciator bits while preserving AMB marker. This is a proposed alternative for two-digit negatives, not a recovered stock routine: must verify third physical digit capacity and decimal-point/degree behavior. No guessed dedicated sign mask. Default n12_lcd_climate positive-only policy unchanged. Caller must not enable this candidate on hardware without independent qualification.

Tests: all 65536 source byte pairs, 196608 temperature/layout/initial-byte combinations, literal minus and zero, explicit -20 bit pattern, invalid layouts/range/qualification and alias rejection. Compile for Cortex-M4. No live traffic or firmware installation.

External check: Mazda BK manual overview https://www.mazbook.ru/en/Mazda3/BK/main/control/ukazatel-temperatury-okruzhayuschego-vozduha confirms AMB user selection, but does not identify physical segment bits. No physical negative-temperature trace obtained.
