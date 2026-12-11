# Raise N12 GPIO call-site audit

Verified original image. Halfword-aligned direct branch candidates; literal pools may generate false positives. No hardware operations.

## GPIO init (3bac) — 20 candidates

### Call 050a
~~~text
04da movs      r1, #7
04dc movs      r0, #0
04de bl        #0x8002a68
04e2 mov.w     r1, #0x7000
04e6 mov.w     r0, #0x20000
04ea bl        #0x8006b24
04ee movs      r1, #1
04f0 movs      r0, #4
04f2 bl        #0x8006bc4
04f6 mov       r0, sp
04f8 bl        #0x8006480
04fc movs      r0, #8
04fe strh.w    r0, [sp]
0502 movs      r4, #3
0504 mov       r1, sp
0506 ldr       r0, [pc, #0x1c] ; literal 0524 = 40010800
0508 str       r4, [sp, #8]
050a bl        #0x800632c
050e movs      r0, #2
~~~

### Call 051a
~~~text
04ea bl        #0x8006b24
04ee movs      r1, #1
04f0 movs      r0, #4
04f2 bl        #0x8006bc4
04f6 mov       r0, sp
04f8 bl        #0x8006480
04fc movs      r0, #8
04fe strh.w    r0, [sp]
0502 movs      r4, #3
0504 mov       r1, sp
0506 ldr       r0, [pc, #0x1c] ; literal 0524 = 40010800
0508 str       r4, [sp, #8]
050a bl        #0x800632c
050e movs      r0, #2
0510 strh.w    r0, [sp]
0514 mov       r1, sp
0516 ldr       r0, [pc, #0x10] ; literal 0528 = 40010c00
0518 str       r4, [sp, #8]
051a bl        #0x800632c
051e bl        #0x8002be4
~~~

### Call 06c4
~~~text
0694 movs      r4, r5
0696 strb.w    r5, [sp, #0x2d]
069a strb.w    r5, [sp, #0x2e]
069e strb.w    r6, [sp, #0x2f]
06a2 add       r0, sp, #0x2c
06a4 bl        #0x8006a2c
06a8 add       r0, sp, #0xc
06aa bl        #0x8006480
06ae ldr       r7, [pc, #0x1b0] ; literal 0860 = 40010800
06b0 mov.w     r8, #0x800
06b4 strh.w    r8, [sp, #0xc]
06b8 str       r5, [sp, #0x14]
06ba strb.w    r6, [sp, #0x10]
06be add       r1, sp, #0xc
06c0 mov       r0, r7
06c2 str       r6, [sp, #0x18]
06c4 bl        #0x800632c
06c8 lsls      r0, r6, #0xc
~~~

### Call 06d6
~~~text
06a6 cdp2      p8, #0, c10, c2, c3, #0
06aa bl        #0x8006480
06ae ldr       r7, [pc, #0x1b0] ; literal 0860 = 40010800
06b0 mov.w     r8, #0x800
06b4 strh.w    r8, [sp, #0xc]
06b8 str       r5, [sp, #0x14]
06ba strb.w    r6, [sp, #0x10]
06be add       r1, sp, #0xc
06c0 mov       r0, r7
06c2 str       r6, [sp, #0x18]
06c4 bl        #0x800632c
06c8 lsls      r0, r6, #0xc
06ca strh.w    r0, [sp, #0xc]
06ce movs      r0, #2
06d0 str       r0, [sp, #0x14]
06d2 add       r1, sp, #0xc
06d4 mov       r0, r7
06d6 bl        #0x800632c
06da ldr       r7, [pc, #0x188] ; literal 0864 = 40006400
06dc mov       r0, r7
~~~

### Call 08ec
~~~text
08bc movs      r1, #1
08be movs      r0, #8
08c0 bl        #0x8006bc4
08c4 movs      r1, #1
08c6 movs      r0, #0x10
08c8 bl        #0x8006bc4
08cc movs      r4, #1
08ce ldr.w     sb, [pc, #0x58] ; literal 0928 = 40010c00
08d2 strh.w    r4, [sp]
08d6 movs      r5, #0
08d8 movs      r6, #0x11
08da movs      r7, #0xf
08dc strb.w    r5, [sp, #4]
08e0 str       r4, [sp, #8]
08e2 strb.w    r6, [sp, #2]
08e6 mov       r1, sp
08e8 mov       r0, sb
08ea str       r7, [sp, #0xc]
08ec bl        #0x800632c
08f0 mov.w     r8, #0x2000
~~~

### Call 0908
~~~text
08d8 movs      r6, #0x11
08da movs      r7, #0xf
08dc strb.w    r5, [sp, #4]
08e0 str       r4, [sp, #8]
08e2 strb.w    r6, [sp, #2]
08e6 mov       r1, sp
08e8 mov       r0, sb
08ea str       r7, [sp, #0xc]
08ec bl        #0x800632c
08f0 mov.w     r8, #0x2000
08f4 strh.w    r8, [sp]
08f8 strb.w    r5, [sp, #4]
08fc str       r4, [sp, #8]
08fe strb.w    r6, [sp, #2]
0902 mov       r1, sp
0904 mov       r0, sb
0906 str       r7, [sp, #0xc]
0908 bl        #0x800632c
090c strh.w    r8, [sp]
~~~

### Call 0920
~~~text
08f0 mov.w     r8, #0x2000
08f4 strh.w    r8, [sp]
08f8 strb.w    r5, [sp, #4]
08fc str       r4, [sp, #8]
08fe strb.w    r6, [sp, #2]
0902 mov       r1, sp
0904 mov       r0, sb
0906 str       r7, [sp, #0xc]
0908 bl        #0x800632c
090c strh.w    r8, [sp]
0910 strb.w    r5, [sp, #4]
0914 str       r4, [sp, #8]
0916 strb.w    r6, [sp, #2]
091a mov       r1, sp
091c ldr       r0, [pc, #0xc] ; literal 092c = 40011000
091e str       r7, [sp, #0xc]
0920 bl        #0x800632c
0924 pop.w     {r0, r1, r2, r3, r4, r5, r6, r7, r8, sb, sl, pc}
~~~

### Call 095a
~~~text
092a ands      r1, r0
092c asrs      r0, r0, #0x20
092e ands      r1, r0
0930 push      {r0, r1, r2, r3, r4, lr}
0932 movs      r1, #1
0934 movs      r0, #8
0936 bl        #0x8006bc4
093a movs      r0, #0xf
093c str       r0, [sp, #0xc]
093e mov.w     r0, #0x1000
0942 strh.w    r0, [sp]
0946 movs      r0, #0x11
0948 strb.w    r0, [sp, #2]
094c movs      r0, #0
094e strb.w    r0, [sp, #4]
0952 movs      r0, #1
0954 str       r0, [sp, #8]
0956 mov       r1, sp
0958 ldr       r0, [pc, #8] ; literal 0964 = 40010c00
095a bl        #0x800632c
095e bl        #0x80030e8
~~~

### Call 0c2c
~~~text
0bfc bl        #0x8006a2c
0c00 movs      r1, #1
0c02 movs      r0, #4
0c04 bl        #0x8006bc4
0c08 movs      r1, #1
0c0a lsls      r0, r1, #0xe
0c0c bl        #0x8006bc4
0c10 mov       r0, sp
0c12 bl        #0x8006480
0c16 movs      r0, #2
0c18 movs      r5, #4
0c1a strd      r0, r5, [sp, #8]
0c1e ldr.w     r8, [pc, #0x80] ; literal 0ca0 = 40010800
0c22 lsls      r7, r6, #9
0c24 strh.w    r7, [sp]
0c28 mov       r1, sp
0c2a mov       r0, r8
0c2c bl        #0x800632c
0c30 lsls      r0, r5, #8
~~~

### Call 0c40
~~~text
0c10 mov       r0, sp
0c12 bl        #0x8006480
0c16 movs      r0, #2
0c18 movs      r5, #4
0c1a strd      r0, r5, [sp, #8]
0c1e ldr.w     r8, [pc, #0x80] ; literal 0ca0 = 40010800
0c22 lsls      r7, r6, #9
0c24 strh.w    r7, [sp]
0c28 mov       r1, sp
0c2a mov       r0, r8
0c2c bl        #0x800632c
0c30 lsls      r0, r5, #8
0c32 strh.w    r0, [sp]
0c36 strb.w    r6, [sp, #4]
0c3a mov       r1, sp
0c3c mov       r0, r8
0c3e str       r5, [sp, #0xc]
0c40 bl        #0x800632c
0c44 add       r0, sp, #0x10
~~~

### Call 40d0
~~~text
40a0 str       r0, [r1, #0x40]
40a2 bx        lr
40a4 lsls      r0, r4, #1
40a6 movs      r0, #0
40a8 push      {r4, r5, r6, r7, lr}
40aa sub       sp, #0x24
40ac mov       r0, sp
40ae bl        #0x8006480
40b2 movs      r1, #1
40b4 movw      r0, #0x1005
40b8 bl        #0x8006bc4
40bc movs      r6, #2
40be movs      r4, #0
40c0 movs      r0, #0x20
40c2 ldr       r7, [pc, #0xa4] ; literal 4168 = 40010800
40c4 strd      r6, r4, [sp, #8]
40c8 strh.w    r0, [sp]
40cc mov       r1, sp
40ce mov       r0, r7
40d0 bl        #0x800632c
40d4 movs      r0, #0x80
~~~

### Call 40de
~~~text
40ae bl        #0x8006480
40b2 movs      r1, #1
40b4 movw      r0, #0x1005
40b8 bl        #0x8006bc4
40bc movs      r6, #2
40be movs      r4, #0
40c0 movs      r0, #0x20
40c2 ldr       r7, [pc, #0xa4] ; literal 4168 = 40010800
40c4 strd      r6, r4, [sp, #8]
40c8 strh.w    r0, [sp]
40cc mov       r1, sp
40ce mov       r0, r7
40d0 bl        #0x800632c
40d4 movs      r0, #0x80
40d6 strh.w    r0, [sp]
40da mov       r1, sp
40dc mov       r0, r7
40de bl        #0x800632c
40e2 movs      r0, #0x40
~~~

### Call 40f0
~~~text
40c0 movs      r0, #0x20
40c2 ldr       r7, [pc, #0xa4] ; literal 4168 = 40010800
40c4 strd      r6, r4, [sp, #8]
40c8 strh.w    r0, [sp]
40cc mov       r1, sp
40ce mov       r0, r7
40d0 bl        #0x800632c
40d4 movs      r0, #0x80
40d6 strh.w    r0, [sp]
40da mov       r1, sp
40dc mov       r0, r7
40de bl        #0x800632c
40e2 movs      r0, #0x40
40e4 strh.w    r0, [sp]
40e8 movs      r5, #1
40ea mov       r1, sp
40ec mov       r0, r7
40ee str       r5, [sp, #8]
40f0 bl        #0x800632c
40f4 movs      r0, #0x10
~~~

### Call 4100
~~~text
40d0 bl        #0x800632c
40d4 movs      r0, #0x80
40d6 strh.w    r0, [sp]
40da mov       r1, sp
40dc mov       r0, r7
40de bl        #0x800632c
40e2 movs      r0, #0x40
40e4 strh.w    r0, [sp]
40e8 movs      r5, #1
40ea mov       r1, sp
40ec mov       r0, r7
40ee str       r5, [sp, #8]
40f0 bl        #0x800632c
40f4 movs      r0, #0x10
40f6 strh.w    r0, [sp]
40fa mov       r1, sp
40fc mov       r0, r7
40fe str       r5, [sp, #8]
4100 bl        #0x800632c
4104 movs      r0, #4
~~~

### Call 4110
~~~text
40e0 stc2l     p0, c2, [r5, #-0x100]!
40e4 strh.w    r0, [sp]
40e8 movs      r5, #1
40ea mov       r1, sp
40ec mov       r0, r7
40ee str       r5, [sp, #8]
40f0 bl        #0x800632c
40f4 movs      r0, #0x10
40f6 strh.w    r0, [sp]
40fa mov       r1, sp
40fc mov       r0, r7
40fe str       r5, [sp, #8]
4100 bl        #0x800632c
4104 movs      r0, #4
4106 strh.w    r0, [sp]
410a mov       r1, sp
410c mov       r0, r7
410e str       r5, [sp, #8]
4110 bl        #0x800632c
4114 movs      r1, #0x10
4116 mov       r0, r7
~~~

### Call 5202
~~~text
51d2 movs      r2, #4
51d4 adds      r1, r1, #1
51d6 movs      r0, #0x99
51d8 bl        #0x800357c
51dc ldrb      r0, [r5, #1]
51de cbnz      r0, #0x80079dc
51e0 movs      r4, #1
51e2 strb      r4, [r5, #1]
51e4 movs      r0, #4
51e6 strh.w    r0, [sp]
51ea strb.w    r6, [sp, #4]
51ee movs      r5, #0x11
51f0 str       r4, [sp, #8]
51f2 b         #0x8007976
51f4 b         #0x8007a1e
51f6 movs      r7, #0xf
51f8 strb.w    r5, [sp, #2]
51fc mov       r1, sp
51fe mov       r0, r8
5200 str       r7, [sp, #0xc]
5202 bl        #0x800632c
5206 movs      r0, #0x10
~~~

### Call 521c
~~~text
51ec str       r4, [r0]
51ee movs      r5, #0x11
51f0 str       r4, [sp, #8]
51f2 b         #0x8007976
51f4 b         #0x8007a1e
51f6 movs      r7, #0xf
51f8 strb.w    r5, [sp, #2]
51fc mov       r1, sp
51fe mov       r0, r8
5200 str       r7, [sp, #0xc]
5202 bl        #0x800632c
5206 movs      r0, #0x10
5208 strh.w    r0, [sp]
520c strb.w    r6, [sp, #4]
5210 str       r4, [sp, #8]
5212 strb.w    r5, [sp, #2]
5216 mov       r1, sp
5218 mov       r0, r8
521a str       r7, [sp, #0xc]
521c bl        #0x800632c
5220 movs      r0, #0x20
~~~

### Call 5236
~~~text
5206 movs      r0, #0x10
5208 strh.w    r0, [sp]
520c strb.w    r6, [sp, #4]
5210 str       r4, [sp, #8]
5212 strb.w    r5, [sp, #2]
5216 mov       r1, sp
5218 mov       r0, r8
521a str       r7, [sp, #0xc]
521c bl        #0x800632c
5220 movs      r0, #0x20
5222 strh.w    r0, [sp]
5226 strb.w    r6, [sp, #4]
522a str       r4, [sp, #8]
522c strb.w    r5, [sp, #2]
5230 mov       r1, sp
5232 mov       r0, r8
5234 str       r7, [sp, #0xc]
5236 bl        #0x800632c
523a movs      r0, #0x40
~~~

### Call 5250
~~~text
5220 movs      r0, #0x20
5222 strh.w    r0, [sp]
5226 strb.w    r6, [sp, #4]
522a str       r4, [sp, #8]
522c strb.w    r5, [sp, #2]
5230 mov       r1, sp
5232 mov       r0, r8
5234 str       r7, [sp, #0xc]
5236 bl        #0x800632c
523a movs      r0, #0x40
523c strh.w    r0, [sp]
5240 strb.w    r6, [sp, #4]
5244 str       r4, [sp, #8]
5246 strb.w    r5, [sp, #2]
524a mov       r1, sp
524c mov       r0, r8
524e str       r7, [sp, #0xc]
5250 bl        #0x800632c
5254 movs      r0, #0x80
~~~

### Call 526e
~~~text
523e movs      r0, r0
5240 strb.w    r6, [sp, #4]
5244 str       r4, [sp, #8]
5246 strb.w    r5, [sp, #2]
524a mov       r1, sp
524c mov       r0, r8
524e str       r7, [sp, #0xc]
5250 bl        #0x800632c
5254 movs      r0, #0x80
5256 strh.w    r0, [sp]
525a b         #0x80079de
525c b         #0x80079f2
525e strb.w    r6, [sp, #4]
5262 str       r4, [sp, #8]
5264 strb.w    r5, [sp, #2]
5268 mov       r1, sp
526a mov       r0, r8
526c str       r7, [sp, #0xc]
526e bl        #0x800632c
5272 movs      r2, #9
5274 ldr       r1, [pc, #0x3c] ; literal 52b4 = 20000c64
~~~

## GPIO defaults (3d00) — 4 candidates

### Call 04f8
~~~text
04c8 cmp       r1, r0
04ca bls       #0x8002c46
04cc bx        lr
04ce movs      r0, r0
04d0 push      {r0, r1, r2, r3, r4, lr}
04d2 movs      r1, #1
04d4 lsls      r0, r1, #0xc
04d6 bl        #0x8006b7c
04da movs      r1, #7
04dc movs      r0, #0
04de bl        #0x8002a68
04e2 mov.w     r1, #0x7000
04e6 mov.w     r0, #0x20000
04ea bl        #0x8006b24
04ee movs      r1, #1
04f0 movs      r0, #4
04f2 bl        #0x8006bc4
04f6 mov       r0, sp
04f8 bl        #0x8006480
04fc movs      r0, #8
~~~

### Call 06aa
~~~text
067a strb.w    r5, [sp, #0x2e]
067e movs      r6, #1
0680 strb.w    r6, [sp, #0x2f]
0684 add       r0, sp, #0x2c
0686 bl        #0x8006a2c
068a mov       r0, r7
068c bl        #0x8006a90
0690 movs      r0, #0x38
0692 strb.w    r0, [sp, #0x2c]
0696 strb.w    r5, [sp, #0x2d]
069a strb.w    r5, [sp, #0x2e]
069e strb.w    r6, [sp, #0x2f]
06a2 add       r0, sp, #0x2c
06a4 bl        #0x8006a2c
06a8 add       r0, sp, #0xc
06aa bl        #0x8006480
06ae ldr       r7, [pc, #0x1b0] ; literal 0860 = 40010800
~~~

### Call 0c12
~~~text
~~~

### Call 40ae
~~~text
407e str       r0, [r1, #0x54]
4080 ldr       r0, [r1, #0x38]
4082 str       r0, [r1, #0x4c]
4084 cbz       r0, #0x800680a
4086 subs      r0, r0, #1
4088 str       r0, [r1, #0x4c]
408a str       r0, [r1, #0x38]
408c bx        lr
408e ldr       r0, [r1, #0x3c]
4090 str       r0, [r1, #0x50]
4092 ldr       r0, [r1, #0x78]
4094 str       r0, [r1, #0x54]
4096 ldr       r0, [r1, #0x40]
4098 str       r0, [r1, #0x4c]
409a cbz       r0, #0x8006820
409c subs      r0, r0, #1
409e str       r0, [r1, #0x4c]
40a0 str       r0, [r1, #0x40]
40a2 bx        lr
40a4 lsls      r0, r4, #1
40a6 movs      r0, #0
40a8 push      {r4, r5, r6, r7, lr}
40aa sub       sp, #0x24
40ac mov       r0, sp
40ae bl        #0x8006480
40b2 movs      r1, #1
~~~

## GPIO set (3d16) — 24 candidates

### Call 1152
~~~text
1122 movs      r0, r0
1124 lsls      r4, r5, #3
1126 movs      r0, #0
1128 bx        lr
112a movs      r0, r0
112c push.w    {r4, r5, r6, r7, r8, sb, sl, lr}
1130 ldr.w     sb, [pc, #0x70] ; literal 11a4 = 40010c00
1134 ldr       r7, [pc, #0x70] ; literal 11a8 = 40010800
1136 mov       r8, r0
1138 movs      r4, #0
113a mov.w     sl, #0x8000
113e mov.w     r6, #0x100
1142 mov.w     r5, #0x640
1146 lsr.w     r0, r8, r4
114a lsls      r0, r0, #0x1f
114c mov       r1, sl
114e mov       r0, sb
1150 beq       #0x80038d8
1152 bl        #0x8006496
1156 b         #0x80038dc
~~~

### Call 116e
~~~text
113e mov.w     r6, #0x100
1142 mov.w     r5, #0x640
1146 lsr.w     r0, r8, r4
114a lsls      r0, r0, #0x1f
114c mov       r1, sl
114e mov       r0, sb
1150 beq       #0x80038d8
1152 bl        #0x8006496
1156 b         #0x80038dc
1158 bl        #0x8003ffc
115c mov       r1, r6
115e mov       r0, r7
1160 bl        #0x8003ffc
1164 mov       r0, r5
1166 bl        #0x800765c
116a mov       r1, r6
116c mov       r0, r7
116e bl        #0x8006496
1172 mov       r0, r5
~~~

### Call 1196
~~~text
1166 bl        #0x800765c
116a mov       r1, r6
116c mov       r0, r7
116e bl        #0x8006496
1172 mov       r0, r5
1174 bl        #0x800765c
1178 adds      r4, r4, #1
117a cmp       r4, #8
117c blt       #0x80038c6
117e mov.w     r6, #0x4000
1182 mov       r1, r6
1184 mov       r4, sb
1186 mov       r0, sb
1188 bl        #0x8003ffc
118c mov       r0, r5
118e bl        #0x800765c
1192 mov       r1, r6
1194 mov       r0, r4
1196 bl        #0x8006496
119a mov       r0, r5
~~~

### Call 12ca
~~~text
129a ands      r0, r2
129c ldr       r1, [pc, #8] ; literal 12a8 = 200003cc
129e movs      r0, #0x12
12a0 b.w       #0x800357c
12a4 pop       {r4, pc}
12a6 movs      r0, r0
12a8 lsls      r4, r1, #0xf
12aa movs      r0, #0
12ac push      {r4, r5, r6, lr}
12ae ldr       r5, [pc, #0xd0] ; literal 1380 = 200003b4
12b0 movs      r4, #1
12b2 ldrb      r0, [r5, #1]
12b4 cmp       r0, #1
12b6 beq       #0x8003a44
12b8 add.w     r0, r5, #0x13
12bc strb      r4, [r5, #1]
12be ldrb      r0, [r0]
12c0 bl        #0x80038ac
12c4 mov.w     r1, #0x2000
12c8 ldr       r0, [pc, #0xb8] ; literal 1384 = 40011000
12ca bl        #0x8006496
12ce ldrb      r0, [r5, #3]
12d0 cbnz      r0, #0x8003a54
~~~

### Call 2ca4
~~~text
2c74 ldrb      r0, [r5]
2c76 beq       #0x80053fe
2c78 orr       r0, r0, #8
2c7c b         #0x8005402
2c7e bic       r0, r0, #8
2c82 strb      r0, [r5]
2c84 ldrb      r0, [r4]
2c86 lsls      r0, r0, #0x1e
2c88 ldrb      r0, [r5]
2c8a bpl       #0x8005412
2c8c orr       r0, r0, #2
2c90 b         #0x8005416
2c92 bic       r0, r0, #2
2c96 strb      r0, [r5]
2c98 ldrb      r0, [r4]
2c9a mov.w     r1, #0x2000
2c9e lsls      r0, r0, #0x1d
2ca0 ldr       r0, [pc, #0x44] ; literal 2ce8 = 40011000
2ca2 bpl       #0x8005430
2ca4 bl        #0x8006496
2ca8 ldrb      r0, [r5]
~~~

### Call 4118
~~~text
40e8 movs      r5, #1
40ea mov       r1, sp
40ec mov       r0, r7
40ee str       r5, [sp, #8]
40f0 bl        #0x800632c
40f4 movs      r0, #0x10
40f6 strh.w    r0, [sp]
40fa mov       r1, sp
40fc mov       r0, r7
40fe str       r5, [sp, #8]
4100 bl        #0x800632c
4104 movs      r0, #4
4106 strh.w    r0, [sp]
410a mov       r1, sp
410c mov       r0, r7
410e str       r5, [sp, #8]
4110 bl        #0x800632c
4114 movs      r1, #0x10
4116 mov       r0, r7
4118 bl        #0x8006496
411c movs      r1, #4
411e mov       r0, r7
~~~

### Call 4120
~~~text
40f0 bl        #0x800632c
40f4 movs      r0, #0x10
40f6 strh.w    r0, [sp]
40fa mov       r1, sp
40fc mov       r0, r7
40fe str       r5, [sp, #8]
4100 bl        #0x800632c
4104 movs      r0, #4
4106 strh.w    r0, [sp]
410a mov       r1, sp
410c mov       r0, r7
410e str       r5, [sp, #8]
4110 bl        #0x800632c
4114 movs      r1, #0x10
4116 mov       r0, r7
4118 bl        #0x8006496
411c movs      r1, #4
411e mov       r0, r7
4120 bl        #0x8006496
4124 strh.w    r4, [sp, #0x10]
~~~

### Call 41d6
~~~text
41a6 blx       lr
41a8 ldr       r7, [pc, #0xf8] ; literal 42a4 = 40010800
41aa mov       r4, r1
41ac mov       r5, r0
41ae mov       r6, r3
41b0 mov       sb, r2
41b2 movs      r1, #0x40
41b4 mov       r0, r7
41b6 ldr.w     r8, [sp, #0x20]
41ba bl        #0x8003ffc
41be cmp       r5, #1
41c0 beq       #0x800694a
41c2 cmp       r5, #2
41c4 beq       #0x800695c
41c6 cbz       r5, #0x8006966
41c8 b         #0x8006976
41ca movs      r1, #0x10
41cc mov       r0, r7
41ce bl        #0x8003ffc
41d2 movs      r1, #4
41d4 mov       r0, r7
41d6 bl        #0x8006496
41da b         #0x8006976
41dc movs      r1, #0x10
~~~

### Call 41e0
~~~text
41b0 mov       sb, r2
41b2 movs      r1, #0x40
41b4 mov       r0, r7
41b6 ldr.w     r8, [sp, #0x20]
41ba bl        #0x8003ffc
41be cmp       r5, #1
41c0 beq       #0x800694a
41c2 cmp       r5, #2
41c4 beq       #0x800695c
41c6 cbz       r5, #0x8006966
41c8 b         #0x8006976
41ca movs      r1, #0x10
41cc mov       r0, r7
41ce bl        #0x8003ffc
41d2 movs      r1, #4
41d4 mov       r0, r7
41d6 bl        #0x8006496
41da b         #0x8006976
41dc movs      r1, #0x10
41de mov       r0, r7
41e0 bl        #0x8006496
41e4 b         #0x800696e
41e6 movs      r1, #0x10
~~~

### Call 420e
~~~text
41de mov       r0, r7
41e0 bl        #0x8006496
41e4 b         #0x800696e
41e6 movs      r1, #0x10
41e8 mov       r0, r7
41ea bl        #0x8003ffc
41ee movs      r1, #4
41f0 mov       r0, r7
41f2 bl        #0x8003ffc
41f6 movs      r0, #0x14
41f8 bl        #0x8005db4
41fc mov       r0, sb
41fe bl        #0x80068f0
4202 movs      r0, #0x28
4204 bl        #0x8005db4
4208 movs      r1, #0x40
420a mov       r5, r7
420c mov       r0, r7
420e bl        #0x8006496
4212 movs      r0, #0x28
~~~

### Call 4232
~~~text
4202 movs      r0, #0x28
4204 bl        #0x8005db4
4208 movs      r1, #0x40
420a mov       r5, r7
420c mov       r0, r7
420e bl        #0x8006496
4212 movs      r0, #0x28
4214 bl        #0x8005db4
4218 cmp       r4, #4
421a beq       #0x80069a6
421c cmp       r4, #5
421e beq       #0x80069b8
4220 cmp       r4, #3
4222 beq       #0x80069c2
4224 b         #0x80069d2
4226 movs      r1, #0x10
4228 mov       r0, r5
422a bl        #0x8003ffc
422e movs      r1, #4
4230 mov       r0, r5
4232 bl        #0x8006496
4236 b         #0x80069d2
4238 movs      r1, #0x10
~~~

### Call 423c
~~~text
420c mov       r0, r7
420e bl        #0x8006496
4212 movs      r0, #0x28
4214 bl        #0x8005db4
4218 cmp       r4, #4
421a beq       #0x80069a6
421c cmp       r4, #5
421e beq       #0x80069b8
4220 cmp       r4, #3
4222 beq       #0x80069c2
4224 b         #0x80069d2
4226 movs      r1, #0x10
4228 mov       r0, r5
422a bl        #0x8003ffc
422e movs      r1, #4
4230 mov       r0, r5
4232 bl        #0x8006496
4236 b         #0x80069d2
4238 movs      r1, #0x10
423a mov       r0, r5
423c bl        #0x8006496
4240 b         #0x80069ca
4242 movs      r1, #0x10
~~~

### Call 426e
~~~text
423e stc2l     p0, c14, [fp, #-0xc]!
4242 movs      r1, #0x10
4244 mov       r0, r5
4246 bl        #0x8003ffc
424a movs      r1, #4
424c mov       r0, r5
424e bl        #0x8003ffc
4252 movs      r4, #0
4254 b         #0x80069fc
4256 movs      r1, #0x40
4258 mov       r0, r5
425a bl        #0x8003ffc
425e ldrb      r0, [r6, r4]
4260 bl        #0x80068f0
4264 movs      r0, #0x14
4266 bl        #0x8005db4
426a movs      r1, #0x40
426c mov       r0, r5
426e bl        #0x8006496
4272 movs      r0, #0x28
~~~

### Call 428a
~~~text
425a bl        #0x8003ffc
425e ldrb      r0, [r6, r4]
4260 bl        #0x80068f0
4264 movs      r0, #0x14
4266 bl        #0x8005db4
426a movs      r1, #0x40
426c mov       r0, r5
426e bl        #0x8006496
4272 movs      r0, #0x28
4274 bl        #0x8005db4
4278 adds      r4, r4, #1
427a uxtb      r4, r4
427c cmp       r4, r8
427e blo       #0x80069d6
4280 movs      r0, #0x3c
4282 bl        #0x8005db4
4286 movs      r1, #0x10
4288 mov       r0, r5
428a bl        #0x8006496
428e movs      r1, #4
4290 mov       r0, r5
~~~

### Call 4292
~~~text
4262 vmov.i32  d2, #0xe4
4266 bl        #0x8005db4
426a movs      r1, #0x40
426c mov       r0, r5
426e bl        #0x8006496
4272 movs      r0, #0x28
4274 bl        #0x8005db4
4278 adds      r4, r4, #1
427a uxtb      r4, r4
427c cmp       r4, r8
427e blo       #0x80069d6
4280 movs      r0, #0x3c
4282 bl        #0x8005db4
4286 movs      r1, #0x10
4288 mov       r0, r5
428a bl        #0x8006496
428e movs      r1, #4
4290 mov       r0, r5
4292 bl        #0x8006496
4296 mov       r0, r5
~~~

### Call 429e
~~~text
426e bl        #0x8006496
4272 movs      r0, #0x28
4274 bl        #0x8005db4
4278 adds      r4, r4, #1
427a uxtb      r4, r4
427c cmp       r4, r8
427e blo       #0x80069d6
4280 movs      r0, #0x3c
4282 bl        #0x8005db4
4286 movs      r1, #0x10
4288 mov       r0, r5
428a bl        #0x8006496
428e movs      r1, #4
4290 mov       r0, r5
4292 bl        #0x8006496
4296 mov       r0, r5
4298 pop.w     {r4, r5, r6, r7, r8, sb, sl, lr}
429c movs      r1, #0x40
429e b.w       #0x8006496
42a2 movs      r0, r0
42a4 lsrs      r0, r0, #0x20
~~~

### Call 4fca
~~~text
4f9a bl        #0x8003550
4f9e movs      r0, #0
4fa0 bl        #0x8003248
4fa4 pop.w     {r4, lr}
4fa8 b.w       #0x8003fd8
4fac lsls      r3, r5, #3
4fae movs      r0, #0
4fb0 ldr       r0, [pc, #0x24] ; literal 4fd8 = 200000eb
4fb2 ldrb      r0, [r0]
4fb4 ldr       r2, [pc, #0x28] ; literal 4fe0 = 2000004c
4fb6 lsls      r1, r0, #0x1d
4fb8 ldr       r0, [pc, #0x20] ; literal 4fdc = 40010c00
4fba bpl       #0x800774e
4fbc ldrb      r1, [r2]
4fbe cmp       r1, #0x28
4fc0 bhs       #0x8007748
4fc2 adds      r1, r1, #1
4fc4 strb      r1, [r2]
4fc6 bx        lr
4fc8 movs      r1, #1
4fca b.w       #0x8006496
4fce movs      r1, #0
4fd0 strb      r1, [r2]
~~~

### Call 50dc
~~~text
50ac strb      r0, [r1]
50ae ldrb      r0, [r1]
50b0 bic       r0, r0, #0x10
50b4 strb      r0, [r1]
50b6 adds      r0, r1, #1
50b8 ldrb      r1, [r0]
50ba bic       r1, r1, #0x80
50be strb      r1, [r0]
50c0 ldr       r4, [pc, #0x20] ; literal 50e4 = 40010c00
50c2 movs      r1, #1
50c4 mov       r0, r4
50c6 bl        #0x8003ffc
50ca asrs      r5, r4, #0x11
50cc mov       r1, r5
50ce ldr       r0, [pc, #0x18] ; literal 50e8 = 40011000
50d0 bl        #0x8003ffc
50d4 mov       r1, r5
50d6 mov       r0, r4
50d8 pop.w     {r4, r5, r6, lr}
50dc b.w       #0x8006496
50e0 lsls      r3, r5, #3
50e2 movs      r0, #0
~~~

### Call 513c
~~~text
510c adds      r0, r0, #1
510e uxtb      r0, r0
5110 strb      r0, [r5, #2]
5112 cmp       r0, #0xa
5114 blo       #0x800789c
5116 strb      r6, [r5, #2]
5118 bl        #0x8007a3c
511c ldr       r0, [pc, #0x188] ; literal 52a8 = 200000eb
511e ldrb      r1, [r0]
5120 ldrb      r2, [r0]
5122 asrs      r1, r1, #3
5124 adds      r1, r1, #1
5126 bfi       r2, r1, #3, #1
512a strb      r2, [r0]
512c ldrb      r0, [r0]
512e ldr.w     r8, [pc, #0x180] ; literal 52b0 = 40010800
5132 lsls      r1, r0, #0x1c
5134 ldr       r0, [pc, #0x174] ; literal 52ac = 40010c00
5136 mov.w     r1, #1
513a bpl       #0x80078ec
513c bl        #0x8006496
5140 movs      r1, #0x20
5142 mov       r4, r8
~~~

### Call 5146
~~~text
5116 strb      r6, [r5, #2]
5118 bl        #0x8007a3c
511c ldr       r0, [pc, #0x188] ; literal 52a8 = 200000eb
511e ldrb      r1, [r0]
5120 ldrb      r2, [r0]
5122 asrs      r1, r1, #3
5124 adds      r1, r1, #1
5126 bfi       r2, r1, #3, #1
512a strb      r2, [r0]
512c ldrb      r0, [r0]
512e ldr.w     r8, [pc, #0x180] ; literal 52b0 = 40010800
5132 lsls      r1, r0, #0x1c
5134 ldr       r0, [pc, #0x174] ; literal 52ac = 40010c00
5136 mov.w     r1, #1
513a bpl       #0x80078ec
513c bl        #0x8006496
5140 movs      r1, #0x20
5142 mov       r4, r8
5144 mov       r0, r8
5146 bl        #0x8006496
514a movs      r1, #0x40
514c mov       r0, r4
~~~

### Call 514e
~~~text
511e ldrb      r1, [r0]
5120 ldrb      r2, [r0]
5122 asrs      r1, r1, #3
5124 adds      r1, r1, #1
5126 bfi       r2, r1, #3, #1
512a strb      r2, [r0]
512c ldrb      r0, [r0]
512e ldr.w     r8, [pc, #0x180] ; literal 52b0 = 40010800
5132 lsls      r1, r0, #0x1c
5134 ldr       r0, [pc, #0x174] ; literal 52ac = 40010c00
5136 mov.w     r1, #1
513a bpl       #0x80078ec
513c bl        #0x8006496
5140 movs      r1, #0x20
5142 mov       r4, r8
5144 mov       r0, r8
5146 bl        #0x8006496
514a movs      r1, #0x40
514c mov       r0, r4
514e bl        #0x8006496
5152 movs      r1, #0x80
5154 mov       r0, r4
~~~

### Call 5156
~~~text
5126 bfi       r2, r1, #3, #1
512a strb      r2, [r0]
512c ldrb      r0, [r0]
512e ldr.w     r8, [pc, #0x180] ; literal 52b0 = 40010800
5132 lsls      r1, r0, #0x1c
5134 ldr       r0, [pc, #0x174] ; literal 52ac = 40010c00
5136 mov.w     r1, #1
513a bpl       #0x80078ec
513c bl        #0x8006496
5140 movs      r1, #0x20
5142 mov       r4, r8
5144 mov       r0, r8
5146 bl        #0x8006496
514a movs      r1, #0x40
514c mov       r0, r4
514e bl        #0x8006496
5152 movs      r1, #0x80
5154 mov       r0, r4
5156 bl        #0x8006496
515a movs      r1, #4
515c mov       r0, r4
~~~

### Call 515e
~~~text
512e ldr.w     r8, [pc, #0x180] ; literal 52b0 = 40010800
5132 lsls      r1, r0, #0x1c
5134 ldr       r0, [pc, #0x174] ; literal 52ac = 40010c00
5136 mov.w     r1, #1
513a bpl       #0x80078ec
513c bl        #0x8006496
5140 movs      r1, #0x20
5142 mov       r4, r8
5144 mov       r0, r8
5146 bl        #0x8006496
514a movs      r1, #0x40
514c mov       r0, r4
514e bl        #0x8006496
5152 movs      r1, #0x80
5154 mov       r0, r4
5156 bl        #0x8006496
515a movs      r1, #4
515c mov       r0, r4
515e bl        #0x8006496
5162 movs      r1, #0x10
5164 mov       r0, r4
~~~

### Call 5166
~~~text
5136 mov.w     r1, #1
513a bpl       #0x80078ec
513c bl        #0x8006496
5140 movs      r1, #0x20
5142 mov       r4, r8
5144 mov       r0, r8
5146 bl        #0x8006496
514a movs      r1, #0x40
514c mov       r0, r4
514e bl        #0x8006496
5152 movs      r1, #0x80
5154 mov       r0, r4
5156 bl        #0x8006496
515a movs      r1, #4
515c mov       r0, r4
515e bl        #0x8006496
5162 movs      r1, #0x10
5164 mov       r0, r4
5166 bl        #0x8006496
516a b         #0x800791a
~~~

## GPIO reset (187c) — 22 candidates

### Call 096e
~~~text
093e mov.w     r0, #0x1000
0942 strh.w    r0, [sp]
0946 movs      r0, #0x11
0948 strb.w    r0, [sp, #2]
094c movs      r0, #0
094e strb.w    r0, [sp, #4]
0952 movs      r0, #1
0954 str       r0, [sp, #8]
0956 mov       r1, sp
0958 ldr       r0, [pc, #8] ; literal 0964 = 40010c00
095a bl        #0x800632c
095e bl        #0x80030e8
0962 pop       {r0, r1, r2, r3, r4, pc}
0964 lsrs      r0, r0, #0x10
0966 ands      r1, r0
0968 mov.w     r1, #0x1000
096c ldr       r0, [pc, #4] ; literal 0974 = 40010c00
096e b.w       #0x8003ffc
0972 movs      r0, r0
0974 lsrs      r0, r0, #0x10
~~~

### Call 1158
~~~text
1128 bx        lr
112a movs      r0, r0
112c push.w    {r4, r5, r6, r7, r8, sb, sl, lr}
1130 ldr.w     sb, [pc, #0x70] ; literal 11a4 = 40010c00
1134 ldr       r7, [pc, #0x70] ; literal 11a8 = 40010800
1136 mov       r8, r0
1138 movs      r4, #0
113a mov.w     sl, #0x8000
113e mov.w     r6, #0x100
1142 mov.w     r5, #0x640
1146 lsr.w     r0, r8, r4
114a lsls      r0, r0, #0x1f
114c mov       r1, sl
114e mov       r0, sb
1150 beq       #0x80038d8
1152 bl        #0x8006496
1156 b         #0x80038dc
1158 bl        #0x8003ffc
115c mov       r1, r6
115e mov       r0, r7
~~~

### Call 1160
~~~text
1130 ldr.w     sb, [pc, #0x70] ; literal 11a4 = 40010c00
1134 ldr       r7, [pc, #0x70] ; literal 11a8 = 40010800
1136 mov       r8, r0
1138 movs      r4, #0
113a mov.w     sl, #0x8000
113e mov.w     r6, #0x100
1142 mov.w     r5, #0x640
1146 lsr.w     r0, r8, r4
114a lsls      r0, r0, #0x1f
114c mov       r1, sl
114e mov       r0, sb
1150 beq       #0x80038d8
1152 bl        #0x8006496
1156 b         #0x80038dc
1158 bl        #0x8003ffc
115c mov       r1, r6
115e mov       r0, r7
1160 bl        #0x8003ffc
1164 mov       r0, r5
~~~

### Call 1188
~~~text
1158 bl        #0x8003ffc
115c mov       r1, r6
115e mov       r0, r7
1160 bl        #0x8003ffc
1164 mov       r0, r5
1166 bl        #0x800765c
116a mov       r1, r6
116c mov       r0, r7
116e bl        #0x8006496
1172 mov       r0, r5
1174 bl        #0x800765c
1178 adds      r4, r4, #1
117a cmp       r4, #8
117c blt       #0x80038c6
117e mov.w     r6, #0x4000
1182 mov       r1, r6
1184 mov       r4, sb
1186 mov       r0, sb
1188 bl        #0x8003ffc
118c mov       r0, r5
~~~

### Call 2cb0
~~~text
2c80 movs      r0, r1
2c82 strb      r0, [r5]
2c84 ldrb      r0, [r4]
2c86 lsls      r0, r0, #0x1e
2c88 ldrb      r0, [r5]
2c8a bpl       #0x8005412
2c8c orr       r0, r0, #2
2c90 b         #0x8005416
2c92 bic       r0, r0, #2
2c96 strb      r0, [r5]
2c98 ldrb      r0, [r4]
2c9a mov.w     r1, #0x2000
2c9e lsls      r0, r0, #0x1d
2ca0 ldr       r0, [pc, #0x44] ; literal 2ce8 = 40011000
2ca2 bpl       #0x8005430
2ca4 bl        #0x8006496
2ca8 ldrb      r0, [r5]
2caa orr       r0, r0, #4
2cae b         #0x800543a
2cb0 bl        #0x8003ffc
2cb4 ldrb      r0, [r5]
~~~

### Call 41ba
~~~text
418a movs      r1, #1
418c mov       r0, r4
418e bl        #0x8006d62
4192 cmp       r0, #0
4194 beq       #0x800690a
4196 mov       r0, r4
4198 bl        #0x8006d70
419c uxtb      r0, r0
419e pop       {r4, r5, r6, pc}
41a0 adds      r0, #0
41a2 ands      r1, r0
41a4 push.w    {r4, r5, r6, r7, r8, sb, sl, lr}
41a8 ldr       r7, [pc, #0xf8] ; literal 42a4 = 40010800
41aa mov       r4, r1
41ac mov       r5, r0
41ae mov       r6, r3
41b0 mov       sb, r2
41b2 movs      r1, #0x40
41b4 mov       r0, r7
41b6 ldr.w     r8, [sp, #0x20]
41ba bl        #0x8003ffc
41be cmp       r5, #1
41c0 beq       #0x800694a
~~~

### Call 41ce
~~~text
419e pop       {r4, r5, r6, pc}
41a0 adds      r0, #0
41a2 ands      r1, r0
41a4 push.w    {r4, r5, r6, r7, r8, sb, sl, lr}
41a8 ldr       r7, [pc, #0xf8] ; literal 42a4 = 40010800
41aa mov       r4, r1
41ac mov       r5, r0
41ae mov       r6, r3
41b0 mov       sb, r2
41b2 movs      r1, #0x40
41b4 mov       r0, r7
41b6 ldr.w     r8, [sp, #0x20]
41ba bl        #0x8003ffc
41be cmp       r5, #1
41c0 beq       #0x800694a
41c2 cmp       r5, #2
41c4 beq       #0x800695c
41c6 cbz       r5, #0x8006966
41c8 b         #0x8006976
41ca movs      r1, #0x10
41cc mov       r0, r7
41ce bl        #0x8003ffc
41d2 movs      r1, #4
41d4 mov       r0, r7
~~~

### Call 41ea
~~~text
41ba bl        #0x8003ffc
41be cmp       r5, #1
41c0 beq       #0x800694a
41c2 cmp       r5, #2
41c4 beq       #0x800695c
41c6 cbz       r5, #0x8006966
41c8 b         #0x8006976
41ca movs      r1, #0x10
41cc mov       r0, r7
41ce bl        #0x8003ffc
41d2 movs      r1, #4
41d4 mov       r0, r7
41d6 bl        #0x8006496
41da b         #0x8006976
41dc movs      r1, #0x10
41de mov       r0, r7
41e0 bl        #0x8006496
41e4 b         #0x800696e
41e6 movs      r1, #0x10
41e8 mov       r0, r7
41ea bl        #0x8003ffc
41ee movs      r1, #4
41f0 mov       r0, r7
~~~

### Call 41f2
~~~text
41c2 cmp       r5, #2
41c4 beq       #0x800695c
41c6 cbz       r5, #0x8006966
41c8 b         #0x8006976
41ca movs      r1, #0x10
41cc mov       r0, r7
41ce bl        #0x8003ffc
41d2 movs      r1, #4
41d4 mov       r0, r7
41d6 bl        #0x8006496
41da b         #0x8006976
41dc movs      r1, #0x10
41de mov       r0, r7
41e0 bl        #0x8006496
41e4 b         #0x800696e
41e6 movs      r1, #0x10
41e8 mov       r0, r7
41ea bl        #0x8003ffc
41ee movs      r1, #4
41f0 mov       r0, r7
41f2 bl        #0x8003ffc
41f6 movs      r0, #0x14
~~~

### Call 422a
~~~text
~~~

### Call 4246
~~~text
~~~

### Call 424e
~~~text
421e beq       #0x80069b8
4220 cmp       r4, #3
4222 beq       #0x80069c2
4224 b         #0x80069d2
4226 movs      r1, #0x10
4228 mov       r0, r5
422a bl        #0x8003ffc
422e movs      r1, #4
4230 mov       r0, r5
4232 bl        #0x8006496
4236 b         #0x80069d2
4238 movs      r1, #0x10
423a mov       r0, r5
423c bl        #0x8006496
4240 b         #0x80069ca
4242 movs      r1, #0x10
4244 mov       r0, r5
4246 bl        #0x8003ffc
424a movs      r1, #4
424c mov       r0, r5
424e bl        #0x8003ffc
4252 movs      r4, #0
4254 b         #0x80069fc
~~~

### Call 425a
~~~text
422a bl        #0x8003ffc
422e movs      r1, #4
4230 mov       r0, r5
4232 bl        #0x8006496
4236 b         #0x80069d2
4238 movs      r1, #0x10
423a mov       r0, r5
423c bl        #0x8006496
4240 b         #0x80069ca
4242 movs      r1, #0x10
4244 mov       r0, r5
4246 bl        #0x8003ffc
424a movs      r1, #4
424c mov       r0, r5
424e bl        #0x8003ffc
4252 movs      r4, #0
4254 b         #0x80069fc
4256 movs      r1, #0x40
4258 mov       r0, r5
425a bl        #0x8003ffc
425e ldrb      r0, [r6, r4]
~~~

### Call 4fd4
~~~text
4fa4 pop.w     {r4, lr}
4fa8 b.w       #0x8003fd8
4fac lsls      r3, r5, #3
4fae movs      r0, #0
4fb0 ldr       r0, [pc, #0x24] ; literal 4fd8 = 200000eb
4fb2 ldrb      r0, [r0]
4fb4 ldr       r2, [pc, #0x28] ; literal 4fe0 = 2000004c
4fb6 lsls      r1, r0, #0x1d
4fb8 ldr       r0, [pc, #0x20] ; literal 4fdc = 40010c00
4fba bpl       #0x800774e
4fbc ldrb      r1, [r2]
4fbe cmp       r1, #0x28
4fc0 bhs       #0x8007748
4fc2 adds      r1, r1, #1
4fc4 strb      r1, [r2]
4fc6 bx        lr
4fc8 movs      r1, #1
4fca b.w       #0x8006496
4fce movs      r1, #0
4fd0 strb      r1, [r2]
4fd2 movs      r1, #1
4fd4 b.w       #0x8003ffc
4fd8 lsls      r3, r5, #3
4fda movs      r0, #0
~~~

### Call 50c6
~~~text
5096 ldrb      r0, [r1]
5098 bic       r0, r0, #2
509c strb      r0, [r1]
509e ldrb      r0, [r1]
50a0 bic       r0, r0, #1
50a4 strb      r0, [r1]
50a6 ldrb      r0, [r1]
50a8 bic       r0, r0, #0x20
50ac strb      r0, [r1]
50ae ldrb      r0, [r1]
50b0 bic       r0, r0, #0x10
50b4 strb      r0, [r1]
50b6 adds      r0, r1, #1
50b8 ldrb      r1, [r0]
50ba bic       r1, r1, #0x80
50be strb      r1, [r0]
50c0 ldr       r4, [pc, #0x20] ; literal 50e4 = 40010c00
50c2 movs      r1, #1
50c4 mov       r0, r4
50c6 bl        #0x8003ffc
50ca asrs      r5, r4, #0x11
50cc mov       r1, r5
~~~

### Call 50d0
~~~text
50a0 bic       r0, r0, #1
50a4 strb      r0, [r1]
50a6 ldrb      r0, [r1]
50a8 bic       r0, r0, #0x20
50ac strb      r0, [r1]
50ae ldrb      r0, [r1]
50b0 bic       r0, r0, #0x10
50b4 strb      r0, [r1]
50b6 adds      r0, r1, #1
50b8 ldrb      r1, [r0]
50ba bic       r1, r1, #0x80
50be strb      r1, [r0]
50c0 ldr       r4, [pc, #0x20] ; literal 50e4 = 40010c00
50c2 movs      r1, #1
50c4 mov       r0, r4
50c6 bl        #0x8003ffc
50ca asrs      r5, r4, #0x11
50cc mov       r1, r5
50ce ldr       r0, [pc, #0x18] ; literal 50e8 = 40011000
50d0 bl        #0x8003ffc
50d4 mov       r1, r5
50d6 mov       r0, r4
~~~

### Call 516c
~~~text
513c bl        #0x8006496
5140 movs      r1, #0x20
5142 mov       r4, r8
5144 mov       r0, r8
5146 bl        #0x8006496
514a movs      r1, #0x40
514c mov       r0, r4
514e bl        #0x8006496
5152 movs      r1, #0x80
5154 mov       r0, r4
5156 bl        #0x8006496
515a movs      r1, #4
515c mov       r0, r4
515e bl        #0x8006496
5162 movs      r1, #0x10
5164 mov       r0, r4
5166 bl        #0x8006496
516a b         #0x800791a
516c bl        #0x8003ffc
5170 movs      r1, #0x20
5172 mov       r4, r8
~~~

### Call 5176
~~~text
5146 bl        #0x8006496
514a movs      r1, #0x40
514c mov       r0, r4
514e bl        #0x8006496
5152 movs      r1, #0x80
5154 mov       r0, r4
5156 bl        #0x8006496
515a movs      r1, #4
515c mov       r0, r4
515e bl        #0x8006496
5162 movs      r1, #0x10
5164 mov       r0, r4
5166 bl        #0x8006496
516a b         #0x800791a
516c bl        #0x8003ffc
5170 movs      r1, #0x20
5172 mov       r4, r8
5174 mov       r0, r8
5176 bl        #0x8003ffc
517a movs      r1, #0x40
517c mov       r0, r4
~~~

### Call 517e
~~~text
514e bl        #0x8006496
5152 movs      r1, #0x80
5154 mov       r0, r4
5156 bl        #0x8006496
515a movs      r1, #4
515c mov       r0, r4
515e bl        #0x8006496
5162 movs      r1, #0x10
5164 mov       r0, r4
5166 bl        #0x8006496
516a b         #0x800791a
516c bl        #0x8003ffc
5170 movs      r1, #0x20
5172 mov       r4, r8
5174 mov       r0, r8
5176 bl        #0x8003ffc
517a movs      r1, #0x40
517c mov       r0, r4
517e bl        #0x8003ffc
5182 movs      r1, #0x80
5184 mov       r0, r4
~~~

### Call 5186
~~~text
5156 bl        #0x8006496
515a movs      r1, #4
515c mov       r0, r4
515e bl        #0x8006496
5162 movs      r1, #0x10
5164 mov       r0, r4
5166 bl        #0x8006496
516a b         #0x800791a
516c bl        #0x8003ffc
5170 movs      r1, #0x20
5172 mov       r4, r8
5174 mov       r0, r8
5176 bl        #0x8003ffc
517a movs      r1, #0x40
517c mov       r0, r4
517e bl        #0x8003ffc
5182 movs      r1, #0x80
5184 mov       r0, r4
5186 bl        #0x8003ffc
518a movs      r1, #4
518c mov       r0, r4
~~~

### Call 518e
~~~text
515e bl        #0x8006496
5162 movs      r1, #0x10
5164 mov       r0, r4
5166 bl        #0x8006496
516a b         #0x800791a
516c bl        #0x8003ffc
5170 movs      r1, #0x20
5172 mov       r4, r8
5174 mov       r0, r8
5176 bl        #0x8003ffc
517a movs      r1, #0x40
517c mov       r0, r4
517e bl        #0x8003ffc
5182 movs      r1, #0x80
5184 mov       r0, r4
5186 bl        #0x8003ffc
518a movs      r1, #4
518c mov       r0, r4
518e bl        #0x8003ffc
5192 movs      r1, #0x10
5194 mov       r0, r4
~~~

### Call 5196
~~~text
5166 bl        #0x8006496
516a b         #0x800791a
516c bl        #0x8003ffc
5170 movs      r1, #0x20
5172 mov       r4, r8
5174 mov       r0, r8
5176 bl        #0x8003ffc
517a movs      r1, #0x40
517c mov       r0, r4
517e bl        #0x8003ffc
5182 movs      r1, #0x80
5184 mov       r0, r4
5186 bl        #0x8003ffc
518a movs      r1, #4
518c mov       r0, r4
518e bl        #0x8003ffc
5192 movs      r1, #0x10
5194 mov       r0, r4
5196 bl        #0x8003ffc
519a ldr       r0, [pc, #0x108] ; literal 52a4 = 2000002f
519c adds      r0, r0, #1
~~~

## APB2 clock (4444) — 9 candidates

### Call 04f2
~~~text
04c2 mov.w     r0, #0x1fe
04c6 adds      r1, r1, #1
04c8 cmp       r1, r0
04ca bls       #0x8002c46
04cc bx        lr
04ce movs      r0, r0
04d0 push      {r0, r1, r2, r3, r4, lr}
04d2 movs      r1, #1
04d4 lsls      r0, r1, #0xc
04d6 bl        #0x8006b7c
04da movs      r1, #7
04dc movs      r0, #0
04de bl        #0x8002a68
04e2 mov.w     r1, #0x7000
04e6 mov.w     r0, #0x20000
04ea bl        #0x8006b24
04ee movs      r1, #1
04f0 movs      r0, #4
04f2 bl        #0x8006bc4
04f6 mov       r0, sp
~~~

### Call 0658
~~~text
~~~

### Call 08b8
~~~text
0888 strb      r0, [r5]
088a b         #0x8003010
088c subs      r4, r4, #1
088e uxth      r4, r4
0890 ldrb      r1, [r5]
0892 mov       r0, r6
0894 bl        #0x8004b48
0898 cmp       r0, #1
089a beq       #0x8003022
089c cmp       r4, #0
089e bne       #0x800300c
08a0 b         #0x8003028
08a2 cbz       r4, #0x8003028
08a4 movs      r0, #1
08a6 pop       {r4, r5, r6, pc}
08a8 movs      r0, #0
08aa pop       {r4, r5, r6, pc}
08ac movs      r7, r4
08ae movs      r0, #0
08b0 push.w    {r0, r1, r2, r3, r4, r5, r6, r7, r8, sb, sl, lr}
08b4 movs      r1, #1
08b6 movs      r0, #4
08b8 bl        #0x8006bc4
08bc movs      r1, #1
08be movs      r0, #8
~~~

### Call 08c0
~~~text
0890 ldrb      r1, [r5]
0892 mov       r0, r6
0894 bl        #0x8004b48
0898 cmp       r0, #1
089a beq       #0x8003022
089c cmp       r4, #0
089e bne       #0x800300c
08a0 b         #0x8003028
08a2 cbz       r4, #0x8003028
08a4 movs      r0, #1
08a6 pop       {r4, r5, r6, pc}
08a8 movs      r0, #0
08aa pop       {r4, r5, r6, pc}
08ac movs      r7, r4
08ae movs      r0, #0
08b0 push.w    {r0, r1, r2, r3, r4, r5, r6, r7, r8, sb, sl, lr}
08b4 movs      r1, #1
08b6 movs      r0, #4
08b8 bl        #0x8006bc4
08bc movs      r1, #1
08be movs      r0, #8
08c0 bl        #0x8006bc4
08c4 movs      r1, #1
08c6 movs      r0, #0x10
~~~

### Call 08c8
~~~text
0898 cmp       r0, #1
089a beq       #0x8003022
089c cmp       r4, #0
089e bne       #0x800300c
08a0 b         #0x8003028
08a2 cbz       r4, #0x8003028
08a4 movs      r0, #1
08a6 pop       {r4, r5, r6, pc}
08a8 movs      r0, #0
08aa pop       {r4, r5, r6, pc}
08ac movs      r7, r4
08ae movs      r0, #0
08b0 push.w    {r0, r1, r2, r3, r4, r5, r6, r7, r8, sb, sl, lr}
08b4 movs      r1, #1
08b6 movs      r0, #4
08b8 bl        #0x8006bc4
08bc movs      r1, #1
08be movs      r0, #8
08c0 bl        #0x8006bc4
08c4 movs      r1, #1
08c6 movs      r0, #0x10
08c8 bl        #0x8006bc4
08cc movs      r4, #1
~~~

### Call 0936
~~~text
0906 str       r7, [sp, #0xc]
0908 bl        #0x800632c
090c strh.w    r8, [sp]
0910 strb.w    r5, [sp, #4]
0914 str       r4, [sp, #8]
0916 strb.w    r6, [sp, #2]
091a mov       r1, sp
091c ldr       r0, [pc, #0xc] ; literal 092c = 40011000
091e str       r7, [sp, #0xc]
0920 bl        #0x800632c
0924 pop.w     {r0, r1, r2, r3, r4, r5, r6, r7, r8, sb, sl, pc}
0928 lsrs      r0, r0, #0x10
092a ands      r1, r0
092c asrs      r0, r0, #0x20
092e ands      r1, r0
0930 push      {r0, r1, r2, r3, r4, lr}
0932 movs      r1, #1
0934 movs      r0, #8
0936 bl        #0x8006bc4
093a movs      r0, #0xf
093c str       r0, [sp, #0xc]
~~~

### Call 0c04
~~~text
0bd4 push.w    {r4, r5, r6, r7, r8, sb, lr}
0bd8 mov       sb, r0
0bda sub       sp, #0x24
0bdc mov.w     r0, #0x700
0be0 bl        #0x8006a90
0be4 movs      r0, #0x25
0be6 strb.w    r0, [sp, #0x20]
0bea movs      r4, #0
0bec strb.w    r4, [sp, #0x21]
0bf0 strb.w    r4, [sp, #0x22]
0bf4 movs      r6, #1
0bf6 strb.w    r6, [sp, #0x23]
0bfa add       r0, sp, #0x20
0bfc bl        #0x8006a2c
0c00 movs      r1, #1
0c02 movs      r0, #4
0c04 bl        #0x8006bc4
0c08 movs      r1, #1
0c0a lsls      r0, r1, #0xe
~~~

### Call 0c0c
~~~text
0bdc mov.w     r0, #0x700
0be0 bl        #0x8006a90
0be4 movs      r0, #0x25
0be6 strb.w    r0, [sp, #0x20]
0bea movs      r4, #0
0bec strb.w    r4, [sp, #0x21]
0bf0 strb.w    r4, [sp, #0x22]
0bf4 movs      r6, #1
0bf6 strb.w    r6, [sp, #0x23]
0bfa add       r0, sp, #0x20
0bfc bl        #0x8006a2c
0c00 movs      r1, #1
0c02 movs      r0, #4
0c04 bl        #0x8006bc4
0c08 movs      r1, #1
0c0a lsls      r0, r1, #0xe
0c0c bl        #0x8006bc4
0c10 mov       r0, sp
~~~

### Call 40b8
~~~text
4088 str       r0, [r1, #0x4c]
408a str       r0, [r1, #0x38]
408c bx        lr
408e ldr       r0, [r1, #0x3c]
4090 str       r0, [r1, #0x50]
4092 ldr       r0, [r1, #0x78]
4094 str       r0, [r1, #0x54]
4096 ldr       r0, [r1, #0x40]
4098 str       r0, [r1, #0x4c]
409a cbz       r0, #0x8006820
409c subs      r0, r0, #1
409e str       r0, [r1, #0x4c]
40a0 str       r0, [r1, #0x40]
40a2 bx        lr
40a4 lsls      r0, r4, #1
40a6 movs      r0, #0
40a8 push      {r4, r5, r6, r7, lr}
40aa sub       sp, #0x24
40ac mov       r0, sp
40ae bl        #0x8006480
40b2 movs      r1, #1
40b4 movw      r0, #0x1005
40b8 bl        #0x8006bc4
40bc movs      r6, #2
40be movs      r4, #0
~~~

## NVIC init (42ac) — 4 candidates

### Call 0686
~~~text
0656 movs      r0, #5
0658 bl        #0x8006bc4
065c movs      r1, #1
065e lsls      r0, r1, #0x19
0660 bl        #0x8006b94
0664 mov.w     r7, #0x600
0668 mov       r0, r7
066a bl        #0x8006a90
066e movs      r0, #0x36
0670 strb.w    r0, [sp, #0x2c]
0674 movs      r5, #0
0676 strb.w    r5, [sp, #0x2d]
067a strb.w    r5, [sp, #0x2e]
067e movs      r6, #1
0680 strb.w    r6, [sp, #0x2f]
0684 add       r0, sp, #0x2c
0686 bl        #0x8006a2c
068a mov       r0, r7
~~~

### Call 06a4
~~~text
0674 movs      r5, #0
0676 strb.w    r5, [sp, #0x2d]
067a strb.w    r5, [sp, #0x2e]
067e movs      r6, #1
0680 strb.w    r6, [sp, #0x2f]
0684 add       r0, sp, #0x2c
0686 bl        #0x8006a2c
068a mov       r0, r7
068c bl        #0x8006a90
0690 movs      r0, #0x38
0692 strb.w    r0, [sp, #0x2c]
0696 strb.w    r5, [sp, #0x2d]
069a strb.w    r5, [sp, #0x2e]
069e strb.w    r6, [sp, #0x2f]
06a2 add       r0, sp, #0x2c
06a4 bl        #0x8006a2c
06a8 add       r0, sp, #0xc
~~~

### Call 0a7e
~~~text
0a4e strh.w    r0, [sp, #6]
0a52 strh.w    r0, [sp, #2]
0a56 mov       r1, sp
0a58 mov       r0, r4
0a5a bl        #0x8007284
0a5e mov.w     r0, #0x600
0a62 bl        #0x8006a90
0a66 movs      r0, #0x1e
0a68 strb.w    r0, [sp, #0x10]
0a6c movs      r1, #1
0a6e strb.w    r1, [sp, #0x11]
0a72 movs      r2, #3
0a74 strb.w    r2, [sp, #0x12]
0a78 strb.w    r1, [sp, #0x13]
0a7c add       r0, sp, #0x10
0a7e bl        #0x8006a2c
0a82 movs      r1, #0
0a84 mov       r0, r4
~~~

### Call 0bfc
~~~text
0bcc lsrs      r4, r7, #0x13
0bce movs      r0, #0
0bd0 subs      r0, #0
0bd2 ands      r1, r0
0bd4 push.w    {r4, r5, r6, r7, r8, sb, lr}
0bd8 mov       sb, r0
0bda sub       sp, #0x24
0bdc mov.w     r0, #0x700
0be0 bl        #0x8006a90
0be4 movs      r0, #0x25
0be6 strb.w    r0, [sp, #0x20]
0bea movs      r4, #0
0bec strb.w    r4, [sp, #0x21]
0bf0 strb.w    r4, [sp, #0x22]
0bf4 movs      r6, #1
0bf6 strb.w    r6, [sp, #0x23]
0bfa add       r0, sp, #0x20
0bfc bl        #0x8006a2c
0c00 movs      r1, #1
0c02 movs      r0, #4
~~~

## Startup initialization ranges
~~~text
--- 064c ---
064c push.w    {r4, r5, r6, r7, r8, lr}
0650 mov       r4, r0
0652 sub       sp, #0x30
0654 movs      r1, #1
0656 movs      r0, #5
0658 bl        #0x8006bc4
065c movs      r1, #1
065e lsls      r0, r1, #0x19
0660 bl        #0x8006b94
0664 mov.w     r7, #0x600
0668 mov       r0, r7
066a bl        #0x8006a90
066e movs      r0, #0x36
0670 strb.w    r0, [sp, #0x2c]
0674 movs      r5, #0
0676 strb.w    r5, [sp, #0x2d]
067a strb.w    r5, [sp, #0x2e]
067e movs      r6, #1
0680 strb.w    r6, [sp, #0x2f]
0684 add       r0, sp, #0x2c
0686 bl        #0x8006a2c
068a mov       r0, r7
068c bl        #0x8006a90
0690 movs      r0, #0x38
0692 strb.w    r0, [sp, #0x2c]
0696 strb.w    r5, [sp, #0x2d]
069a strb.w    r5, [sp, #0x2e]
069e strb.w    r6, [sp, #0x2f]
06a2 add       r0, sp, #0x2c
06a4 bl        #0x8006a2c
06a8 add       r0, sp, #0xc
06aa bl        #0x8006480
06ae ldr       r7, [pc, #0x1b0] ; literal 0860 = 40010800
06b0 mov.w     r8, #0x800
06b4 strh.w    r8, [sp, #0xc]
06b8 str       r5, [sp, #0x14]
06ba strb.w    r6, [sp, #0x10]
06be add       r1, sp, #0xc
06c0 mov       r0, r7
06c2 str       r6, [sp, #0x18]
06c4 bl        #0x800632c
06c8 lsls      r0, r6, #0xc
06ca strh.w    r0, [sp, #0xc]
06ce movs      r0, #2
06d0 str       r0, [sp, #0x14]
06d2 add       r1, sp, #0xc
06d4 mov       r0, r7
06d6 bl        #0x800632c
06da ldr       r7, [pc, #0x188] ; literal 0864 = 40006400
06dc mov       r0, r7
06de bl        #0x8003fde
06e2 mov       r0, sp
06e4 bl        #0x80048d8
06e8 strb.w    r5, [sp, #8]
06ec strb.w    r5, [sp, #9]
06f0 strb.w    r5, [sp, #6]
06f4 strb.w    r6, [sp, #0xa]
06f8 movs      r1, #5
06fa movs      r0, #3
06fc sub.w     r2, r4, #0x500
--- 07d8 ---
07d8 mrrc2     p1, #0, r2, sb, c4
07dc mov       r0, r7
07de bl        #0x80045e0
07e2 movs      r1, #2
07e4 mov       r0, r7
07e6 bl        #0x80045e0
07ea movs      r1, #8
07ec mov       r0, r7
07ee bl        #0x80045e0
07f2 movs      r2, #1
07f4 movs      r1, #0xe
07f6 mov       r0, r7
07f8 bl        #0x8004714
07fc mov.w     r1, #0x8000
0800 mov       r0, r7
0802 bl        #0x80045e0
0806 mov.w     r4, #0x200
080a mov       r1, r4
080c mov       r0, r7
080e bl        #0x80045e0
0812 lsls      r1, r4, #1
0814 mov       r0, r7
0816 bl        #0x80045e0
081a asrs      r1, r4, #1
081c mov       r0, r7
081e bl        #0x80045e0
0822 lsls      r1, r4, #7
0824 mov       r0, r7
0826 bl        #0x80045e0
082a mov       r1, r8
082c mov       r0, r7
082e bl        #0x80045e0
0832 movs      r2, #1
0834 ldr       r1, [pc, #0x30] ; literal 0868 = 00018700
0836 mov       r0, r7
0838 bl        #0x8004714
083c bl        #0x80030b0
0840 ldr       r1, [pc, #0x28] ; literal 086c = 20000828
0842 mov       r2, r4
0844 sub.w     r0, r1, #0x18
0848 bl        #0x8005478
084c ldr       r1, [pc, #0x20] ; literal 0870 = 20000a28
084e mov       r2, r4
--- 0bd4 ---
0bd4 push.w    {r4, r5, r6, r7, r8, sb, lr}
0bd8 mov       sb, r0
0bda sub       sp, #0x24
0bdc mov.w     r0, #0x700
0be0 bl        #0x8006a90
0be4 movs      r0, #0x25
0be6 strb.w    r0, [sp, #0x20]
0bea movs      r4, #0
0bec strb.w    r4, [sp, #0x21]
0bf0 strb.w    r4, [sp, #0x22]
0bf4 movs      r6, #1
0bf6 strb.w    r6, [sp, #0x23]
0bfa add       r0, sp, #0x20
0bfc bl        #0x8006a2c
0c00 movs      r1, #1
0c02 movs      r0, #4
0c04 bl        #0x8006bc4
0c08 movs      r1, #1
0c0a lsls      r0, r1, #0xe
0c0c bl        #0x8006bc4
0c10 mov       r0, sp
0c12 bl        #0x8006480
0c16 movs      r0, #2
0c18 movs      r5, #4
0c1a strd      r0, r5, [sp, #8]
0c1e ldr.w     r8, [pc, #0x80] ; literal 0ca0 = 40010800
0c22 lsls      r7, r6, #9
0c24 strh.w    r7, [sp]
0c28 mov       r1, sp
0c2a mov       r0, r8
0c2c bl        #0x800632c
0c30 lsls      r0, r5, #8
0c32 strh.w    r0, [sp]
0c36 strb.w    r6, [sp, #4]
0c3a mov       r1, sp
0c3c mov       r0, r8
0c3e str       r5, [sp, #0xc]
0c40 bl        #0x800632c
0c44 add       r0, sp, #0x10
0c46 bl        #0x800754c
0c4a strh.w    r4, [sp, #0x14]
0c4e strh.w    r4, [sp, #0x16]
0c52 strh.w    r4, [sp, #0x18]
0c56 strh.w    r4, [sp, #0x1c]
0c5a movs      r0, #0xc
0c5c ldr       r4, [pc, #0x44] ; literal 0ca4 = 40013800
0c5e strh.w    r0, [sp, #0x1a]
0c62 str.w     sb, [sp, #0x10]
0c66 add       r1, sp, #0x10
0c68 mov       r0, r4
0c6a bl        #0x800749c
0c6e movs      r2, #1
0c70 movw      r1, #0x525
0c74 mov       r0, r4
0c76 bl        #0x800740a
0c7a movs      r1, #1
0c7c mov       r0, r4
0c7e bl        #0x800743a
0c82 ldr       r1, [pc, #0x24] ; literal 0ca8 = 20000e08
0c84 mov       r2, r7
0c86 sub.w     r0, r1, #0x118
0c8a bl        #0x8005478
0c8e ldr       r1, [pc, #0x1c] ; literal 0cac = 20001008
--- 40a8 ---
40a8 push      {r4, r5, r6, r7, lr}
40aa sub       sp, #0x24
40ac mov       r0, sp
40ae bl        #0x8006480
40b2 movs      r1, #1
40b4 movw      r0, #0x1005
40b8 bl        #0x8006bc4
40bc movs      r6, #2
40be movs      r4, #0
40c0 movs      r0, #0x20
40c2 ldr       r7, [pc, #0xa4] ; literal 4168 = 40010800
40c4 strd      r6, r4, [sp, #8]
40c8 strh.w    r0, [sp]
40cc mov       r1, sp
40ce mov       r0, r7
40d0 bl        #0x800632c
40d4 movs      r0, #0x80
40d6 strh.w    r0, [sp]
40da mov       r1, sp
40dc mov       r0, r7
40de bl        #0x800632c
40e2 movs      r0, #0x40
40e4 strh.w    r0, [sp]
40e8 movs      r5, #1
40ea mov       r1, sp
40ec mov       r0, r7
40ee str       r5, [sp, #8]
40f0 bl        #0x800632c
40f4 movs      r0, #0x10
40f6 strh.w    r0, [sp]
40fa mov       r1, sp
40fc mov       r0, r7
40fe str       r5, [sp, #8]
4100 bl        #0x800632c
4104 movs      r0, #4
4106 strh.w    r0, [sp]
410a mov       r1, sp
410c mov       r0, r7
410e str       r5, [sp, #8]
4110 bl        #0x800632c
4114 movs      r1, #0x10
4116 mov       r0, r7
4118 bl        #0x8006496
411c movs      r1, #4
411e mov       r0, r7
4120 bl        #0x8006496
4124 strh.w    r4, [sp, #0x10]
4128 mov.w     r0, #0x104
412c strh.w    r0, [sp, #0x12]
4130 strh.w    r5, [sp, #0x18]
4134 lsls      r0, r5, #9
4136 strh.w    r0, [sp, #0x1a]
413a movs      r0, #0x38
413c strh.w    r0, [sp, #0x1c]
4140 strh.w    r4, [sp, #0x14]
4144 strh.w    r4, [sp, #0x1e]
4148 movs      r0, #7
414a ldr       r4, [pc, #0x20] ; literal 416c = 40013000
414c strh.w    r0, [sp, #0x20]
4150 strh.w    r6, [sp, #0x16]
4154 add       r1, sp, #0x10
4156 mov       r0, r4
4158 bl        #0x8006d78
415c movs      r1, #1
415e mov       r0, r4
4160 bl        #0x8006d4e
4164 add       sp, #0x24
4166 pop       {r4, r5, r6, r7, pc}
--- 4fe4 ---
4fe4 push      {r4, lr}
4fe6 bl        #0x8006fa4
4fea mov.w     r0, #0x700
4fee bl        #0x8006b68
4ff2 bl        #0x800649c
4ff6 bl        #0x8007784
4ffa pop.w     {r4, lr}
4ffe b.w       #0x80077b8
5002 movs      r0, r0
5004 push      {r4, lr}
5006 bl        #0x8003030
500a ldr       r0, [pc, #0x24] ; literal 5030 = 200003ca
500c bl        #0x8005e78
5010 bl        #0x8002c50
5014 bl        #0x80036a4
5018 ldr       r0, [pc, #0x18] ; literal 5034 = 20000028
501a ldr       r0, [r0]
501c bl        #0x8002dcc
5020 bl        #0x8003234
5024 bl        #0x8003724
5028 pop.w     {r4, lr}
502c b.w       #0x8003fa0
5030 lsls      r2, r1, #0xf
5032 movs      r0, #0
5034 movs      r0, r5
5036 movs      r0, #0
5038 push      {r4, r5, r6, lr}
503a ldr       r1, [pc, #0xa4] ; literal 50e0 = 200000eb
503c ldrb      r0, [r1]
503e bic       r0, r0, #0x80
5042 strb      r0, [r1]
5044 subs      r0, r1, #1
5046 ldrb      r2, [r0]
5048 bic       r2, r2, #1
504c strb      r2, [r0]
504e ldrb      r2, [r0]
5050 bic       r2, r2, #2
5054 strb      r2, [r0]
5056 ldrb      r2, [r0]
5058 bic       r2, r2, #4
505c strb      r2, [r0]
505e ldrb      r2, [r0]
5060 bic       r2, r2, #8
5064 strb      r2, [r0]
5066 ldrb      r2, [r0]
5068 bic       r2, r2, #0x10
506c strb      r2, [r0]
506e ldrb      r2, [r0]
5070 bic       r2, r2, #0x20
5074 strb      r2, [r0]
5076 ldrb      r2, [r0]
5078 bic       r2, r2, #0x40
507c strb      r2, [r0]
507e ldrb      r2, [r0]
5080 bic       r2, r2, #0x80
5084 strb      r2, [r0]
5086 ldrb      r0, [r1]
5088 bic       r0, r0, #8
508c strb      r0, [r1]
508e ldrb      r0, [r1]
5090 bic       r0, r0, #4
5094 strb      r0, [r1]
5096 ldrb      r0, [r1]
5098 bic       r0, r0, #2
509c strb      r0, [r1]
509e ldrb      r0, [r1]
50a0 bic       r0, r0, #1
50a4 strb      r0, [r1]
50a6 ldrb      r0, [r1]
50a8 bic       r0, r0, #0x20
50ac strb      r0, [r1]
50ae ldrb      r0, [r1]
50b0 bic       r0, r0, #0x10
50b4 strb      r0, [r1]
50b6 adds      r0, r1, #1
50b8 ldrb      r1, [r0]
50ba bic       r1, r1, #0x80
50be strb      r1, [r0]
50c0 ldr       r4, [pc, #0x20] ; literal 50e4 = 40010c00
50c2 movs      r1, #1
50c4 mov       r0, r4
50c6 bl        #0x8003ffc
50ca asrs      r5, r4, #0x11
50cc mov       r1, r5
50ce ldr       r0, [pc, #0x18] ; literal 50e8 = 40011000
50d0 bl        #0x8003ffc
50d4 mov       r1, r5
50d6 mov       r0, r4
50d8 pop.w     {r4, r5, r6, lr}
50dc b.w       #0x8006496
50e0 lsls      r3, r5, #3
50e2 movs      r0, #0
50e4 lsrs      r0, r0, #0x10
50e6 ands      r1, r0
50e8 asrs      r0, r0, #0x20
50ea ands      r1, r0
50ec push.w    {r0, r1, r2, r3, r4, r5, r6, r7, r8, lr}
50f0 ldr       r0, [pc, #0x1b0] ; literal 52a4 = 2000002f
50f2 ldrb      r1, [r0]
50f4 lsls      r1, r1, #0x18
50f6 bpl       #0x8007974
50f8 ldrb      r1, [r0]
50fa bic       r1, r1, #0x80
50fe strb      r1, [r0]
--- 3bac ---
3bac push.w    {r4, r5, r6, r7, r8, sb, sl, fp, lr}
3bb0 ldr.w     sb, [pc, #0x148] ; literal 3cfc = 40010400
3bb4 movs      r3, #0
3bb6 add.w     sl, sb, #4
3bba add.w     fp, sl, #4
3bbe mov.w     ip, #0xf
3bc2 mov.w     r8, #3
3bc6 add.w     lr, fp, #4
3bca b         #0x800646e
3bcc movs      r2, #1
3bce lsls      r2, r3
3bd0 tst       r4, r2
3bd2 beq       #0x8006450
3bd4 ldr       r5, [r1, #8]
3bd6 lsls      r4, r3, #1
3bd8 cmp       r5, #2
3bda beq       #0x8006366
3bdc cmp       r5, #0x12
3bde beq       #0x8006366
3be0 cbz       r5, #0x8006366
3be2 cmp       r5, #3
3be4 bne       #0x8006394
3be6 lsls      r5, r3, #0x1c
3be8 bpl       #0x8006380
3bea ldr       r6, [r0, #0x24]
3bec lsls      r5, r3, #0x1d
3bee lsrs      r5, r5, #0x1b
3bf0 lsl.w     r7, ip, r5
3bf4 bics      r6, r7
3bf6 ldr       r7, [r1, #0xc]
3bf8 lsls      r7, r5
3bfa orrs      r7, r6
3bfc str       r7, [r0, #0x24]
3bfe b         #0x8006394
3c00 ldr       r6, [r0, #0x20]
3c02 lsls      r5, r3, #0x1d
3c04 lsrs      r5, r5, #0x1b
3c06 lsl.w     r7, ip, r5
3c0a bics      r6, r7
3c0c ldr       r7, [r1, #0xc]
3c0e lsls      r7, r5
3c10 orrs      r7, r6
3c12 str       r7, [r0, #0x20]
3c14 ldr       r7, [r0]
3c16 ldrb      r5, [r1, #8]
3c18 and       r6, r5, #0xf
3c1c lsl.w     r5, r8, r4
3c20 bics      r7, r5
3c22 lsls      r6, r4
3c24 orrs      r6, r7
3c26 str       r6, [r0]
3c28 ldr       r7, [r0, #0xc]
3c2a ldrb      r6, [r1, #4]
3c2c bics      r7, r5
3c2e and       r6, r6, #3
3c32 lsls      r6, r4
3c34 orrs      r6, r7
3c36 str       r6, [r0, #0xc]
3c38 ldr       r6, [r1, #8]
3c3a lsls      r7, r6, #0x1e
3c3c beq       #0x80063d2
3c3e cmp       r6, #3
3c40 beq       #0x80063d2
3c42 ldr       r7, [r0, #0x2c]
3c44 ldrb      r6, [r1, #2]
3c46 bics      r7, r5
3c48 and       r6, r6, #3
3c4c lsls      r6, r4
3c4e orrs      r6, r7
3c50 str       r6, [r0, #0x2c]
3c52 ldr       r4, [r0, #8]
3c54 ldrb      r5, [r1, #3]
3c56 bics      r4, r2
3c58 and       r5, r5, #1
3c5c lsls      r5, r3
3c5e orrs      r5, r4
3c60 str       r5, [r0, #8]
3c62 ldrb      r4, [r1, #4]
3c64 cmp       r4, #2
3c66 beq       #0x80063ee
3c68 cmp       r4, #1
3c6a beq       #0x80063f6
3c6c b         #0x80063fc
3c6e ldr       r4, [r0, #0x28]
3c70 orrs      r4, r2
3c72 str       r4, [r0, #0x28]
3c74 b         #0x80063fc
3c76 ldr       r4, [r0, #0x18]
3c78 orrs      r4, r2
3c7a str       r4, [r0, #0x18]
3c7c ldr       r4, [r1, #8]
3c7e cmp       r4, #1
3c80 beq       #0x800640e
3c82 cmp       r4, #2
3c84 beq       #0x800640e
3c86 cmp       r4, #0x11
3c88 beq       #0x800640e
3c8a cmp       r4, #0x12
3c8c bne       #0x800641c
3c8e ldr       r5, [r0, #4]
3c90 ubfx      r4, r4, #4, #1
3c94 bics      r5, r2
3c96 lsls      r4, r3
3c98 orrs      r4, r5
3c9a str       r4, [r0, #4]
3c9c ldr       r5, [r1, #8]
3c9e lsls      r4, r5, #3
3ca0 bpl       #0x800646c
3ca2 ldr.w     r4, [sb]
3ca6 mov       r6, sb
3ca8 bics      r4, r2
3caa lsls      r5, r5, #0xf
3cac bpl       #0x8006430
3cae orrs      r4, r2
3cb0 str       r4, [r6]
3cb2 ldr.w     r4, [sl]
3cb6 mov       r5, sl
3cb8 ldr       r6, [r1, #8]
3cba bics      r4, r2
3cbc lsls      r6, r6, #0xe
3cbe bpl       #0x8006442
3cc0 orrs      r4, r2
3cc2 str       r4, [r5]
3cc4 ldr.w     r4, [fp]
3cc8 mov       r5, fp
3cca bics      r4, r2
3ccc ldr       r6, [r1, #8]
3cce b         #0x8006452
3cd0 b         #0x800646c
3cd2 lsls      r6, r6, #0xb
3cd4 bpl       #0x8006458
3cd6 orrs      r4, r2
3cd8 str       r4, [r5]
3cda ldr.w     r4, [lr]
3cde mov       r5, lr
3ce0 ldr       r6, [r1, #8]
3ce2 bics      r4, r2
3ce4 lsls      r6, r6, #0xa
3ce6 bpl       #0x800646a
3ce8 orrs      r4, r2
3cea str       r4, [r5]
3cec adds      r3, r3, #1
3cee ldrh      r4, [r1]
3cf0 lsrs.w    r2, r4, r3
3cf4 bne.w     #0x800634c
3cf8 pop.w     {r4, r5, r6, r7, r8, sb, sl, fp, pc}
3cfc lsls      r0, r0, #0x10
3cfe ands      r1, r0
3d00 movw      r1, #0xffff
3d04 strh      r1, [r0]
3d06 movs      r1, #0
3d08 strb      r1, [r0, #3]
3d0a movs      r2, #0xf
3d0c strd      r1, r2, [r0, #8]
3d10 strb      r1, [r0, #4]
3d12 strb      r1, [r0, #2]
3d14 bx        lr
3d16 str       r1, [r0, #0x18]
~~~

No pin assignment inferred from an unverified call site. Actual electrical routing requires continuity or capture.
