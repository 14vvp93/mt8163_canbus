# Raise display TX buffer audit

Direct references and calls; candidate halfword alignment, not complete data flow.

## 0x5f4 TX call
~~~text
05f4 bl        #0x8004bdc
05f8 add       sp, #0x14
05fa pop       {r4, r5, pc}
05fc push      {r3, lr}
05fe ldr       r0, [pc, #0x2c] ; literal 062c = 2000081c
0600 bl        #0x80054ea
0604 cmp       r0, #0
0606 bne       #0x8002daa
0608 strb.w    r0, [sp]
060c mov       r2, sp
060e ldr       r1, [pc, #0x20] ; literal 0630 = 20000c28
0610 ldr       r0, [pc, #0x18] ; literal 062c = 2000081c
0612 bl        #0x80054fa
0616 ldr       r1, [pc, #0x18] ; literal 0630 = 20000c28
0618 ldr       r0, [pc, #0x14] ; literal 0630 = 20000c28
061a adds      r1, #0x14
061c bl        #0x8004bec
0620 ldr       r1, [pc, #0xc] ; literal 0630 = 20000c28
0622 ldr       r0, [pc, #0x10] ; literal 0634 = 40006400
0624 adds      r1, #0x14
0626 bl        #0x8002ff4
062a pop       {r3, pc}
062c lsrs      r4, r3, #0x20
062e movs      r0, #0
0630 lsrs      r0, r5, #0x10
0632 movs      r0, #0
0634 str       r0, [r0, #0x40]
0636 ands      r0, r0
0638 push      {r4, lr}
063a bl        #0x80030e8
063e pop.w     {r4, lr}
0642 ldr       r0, [pc, #4] ; literal 0648 = 40006400
0644 b.w       #0x8004bb4
0648 str       r0, [r0, #0x40]
064a ands      r0, r0
064c push.w    {r4, r5, r6, r7, r8, lr}
0650 mov       r4, r0
0652 sub       sp, #0x30
0654 movs      r1, #1
0656 movs      r0, #5
~~~

## 0x102c TX call
~~~text
102c bl        #0x8007610
1030 bl        #0x8007730
1034 movs      r0, #4
1036 bl        #0x8006574
103a movs      r0, #0xa
103c bl        #0x8006574
1040 pop.w     {r4, lr}
1044 movs      r0, #1
1046 b.w       #0x8006aa4
104a movs      r0, r0
104c lsls      r4, r5, #3
104e movs      r0, #0
1050 ldr       r0, [pc, #4] ; literal 1058 = 200000ec
1052 ldrb      r0, [r0]
1054 bx        lr
1056 movs      r0, r0
1058 lsls      r4, r5, #3
105a movs      r0, #0
105c ldr       r0, [pc, #0x68] ; literal 10c8 = 200000ec
105e push      {r4, lr}
1060 ldrb      r0, [r0]
1062 lsls      r0, r0, #0x18
1064 bmi       #0x8003846
1066 ldr       r4, [pc, #0x64] ; literal 10cc = 200003b4
1068 ldrb      r0, [r4, #0x16]
106a cbnz      r0, #0x8003802
106c ldrb      r0, [r4, #0x1c]
106e cbz       r0, #0x8003808
1070 ldrb      r0, [r4, #0x11]
1072 cbnz      r0, #0x8003802
1074 ldrb      r0, [r4, #0xf]
1076 cmp       r0, #0x14
1078 bhs       #0x80037fe
107a adds      r0, r0, #1
107c strb      r0, [r4, #0xf]
107e lsls      r0, r0, #0x1f
1080 bne       #0x8003808
1082 ldr       r0, [pc, #0x4c] ; literal 10d0 = 200004f0
1084 bl        #0x8004bdc
1088 ldrb      r0, [r4, #0x12]
108a adds      r0, r0, #1
108c uxtb      r0, r0
108e strb      r0, [r4, #0x12]
~~~

## 0x1084 TX call
~~~text
1084 bl        #0x8004bdc
1088 ldrb      r0, [r4, #0x12]
108a adds      r0, r0, #1
108c uxtb      r0, r0
108e strb      r0, [r4, #0x12]
1090 cmp       r0, #5
1092 bls       #0x8003824
1094 movs      r0, #0
1096 ldr       r1, [pc, #0x34] ; literal 10cc = 200003b4
1098 strb      r0, [r4, #0x12]
109a movs      r2, #8
109c adds      r1, #0x9a
109e movs      r0, #0x40
10a0 bl        #0x800357c
10a4 ldrb      r0, [r4, #2]
10a6 cmp       r0, #0
10a8 beq       #0x8003846
10aa ldr       r1, [pc, #0x20] ; literal 10cc = 200003b4
10ac movs      r2, #6
10ae adds      r1, #0x6a
10b0 movs      r0, #0x32
10b2 bl        #0x800357c
10b6 ldr       r1, [pc, #0x14] ; literal 10cc = 200003b4
10b8 movs      r2, #6
10ba adds      r1, #0x76
10bc pop.w     {r4, lr}
10c0 movs      r0, #0x33
10c2 b.w       #0x800357c
10c6 pop       {r4, pc}
10c8 lsls      r4, r5, #3
10ca movs      r0, #0
10cc lsls      r4, r6, #0xe
10ce movs      r0, #0
10d0 lsls      r0, r6, #0x13
10d2 movs      r0, #0
10d4 ldr       r0, [pc, #0x30] ; literal 1108 = 200000ec
10d6 push      {r4, lr}
10d8 ldrb      r0, [r0]
10da lsls      r0, r0, #0x18
10dc bmi       #0x8003884
10de ldr       r1, [pc, #0x2c] ; literal 110c = 200003ec
10e0 movs      r2, #2
10e2 subs      r0, r1, #2
10e4 bl        #0x80039c8
~~~

## 0x2e0e 0x200004b4
~~~text
2e0e ldr       r4, [pc, #0x4c] ; literal 2e5c = 200004b4
2e10 movs      r2, #0
2e12 movs      r3, #0x20
2e14 strb      r3, [r4, #0xc]
2e16 strb      r3, [r4, #0xd]
2e18 strb      r3, [r4, #0xe]
2e1a strb      r3, [r4, #0xf]
2e1c strb      r3, [r4, #0x10]
2e1e strb      r3, [r4, #0x11]
2e20 add.w     r5, r4, #0x14
2e24 strb      r3, [r4, #0x12]
2e26 strb      r3, [r5, #0xc]
2e28 strb      r3, [r5, #0xd]
2e2a strb      r3, [r5, #0xe]
2e2c strb      r3, [r5, #0xf]
2e2e strb      r3, [r5, #0x10]
2e30 strb      r3, [r5, #0x11]
2e32 strb      r3, [r5, #0x12]
2e34 b         #0x80055d4
2e36 cmp       r1, #7
2e38 blo       #0x80055be
2e3a cmp       r2, #7
2e3c bhs       #0x80055c6
2e3e adds      r6, r4, r2
2e40 ldrb      r3, [r0, r2]
2e42 strb      r3, [r6, #0xc]
2e44 b         #0x80055d0
2e46 cmp       r2, r1
2e48 bhs       #0x80055d0
2e4a adds      r6, r5, r2
2e4c ldrb      r3, [r0, r2]
2e4e strb      r3, [r6, #5]
2e50 adds      r2, r2, #1
2e52 uxtb      r2, r2
2e54 cmp       r2, r1
2e56 blo       #0x80055b6
2e58 pop       {r4, r5, r6, pc}
2e5a movs      r0, r0
2e5c lsls      r4, r6, #0x12
2e5e movs      r0, #0
2e60 push      {r4, lr}
2e62 ldrb      r1, [r0]
2e64 lsls      r4, r1, #0x1a
2e66 ldr       r1, [pc, #0x100] ; literal 2f68 = 200004a0
2e68 ldrb      r3, [r1, #0x12]
2e6a ldrb      r2, [r1, #0xf]
2e6c bpl       #0x80055fa
2e6e orr       r3, r3, #4
~~~

## 0x2e66 0x200004a0
~~~text
2e66 ldr       r1, [pc, #0x100] ; literal 2f68 = 200004a0
2e68 ldrb      r3, [r1, #0x12]
2e6a ldrb      r2, [r1, #0xf]
2e6c bpl       #0x80055fa
2e6e orr       r3, r3, #4
2e72 strb      r3, [r1, #0x12]
2e74 orr       r2, r2, #0x10
2e78 b         #0x8005604
2e7a bic       r3, r3, #4
2e7e strb      r3, [r1, #0x12]
2e80 bic       r2, r2, #0x10
2e84 strb      r2, [r1, #0xf]
2e86 ldrb      r2, [r0]
2e88 lsls      r2, r2, #0x19
2e8a ldrb      r2, [r1, #0x12]
2e8c bpl       #0x800561c
2e8e orr       r2, r2, #0x10
2e92 strb      r2, [r1, #0x12]
2e94 ldrb      r2, [r1, #0xf]
2e96 orr       r2, r2, #8
2e9a b         #0x8005628
2e9c bic       r2, r2, #0x10
2ea0 strb      r2, [r1, #0x12]
2ea2 ldrb      r2, [r1, #0xf]
2ea4 bic       r2, r2, #8
2ea8 strb      r2, [r1, #0xf]
2eaa ldrb      r2, [r0]
2eac lsls      r2, r2, #0x18
2eae ldrb      r2, [r1, #0x12]
2eb0 bpl       #0x8005638
2eb2 orr       r2, r2, #8
2eb6 b         #0x800563c
2eb8 bic       r2, r2, #8
2ebc strb      r2, [r1, #0x12]
2ebe ldrb      r2, [r0]
2ec0 lsls      r3, r2, #0x1f
2ec2 ldr       r2, [pc, #0xa4] ; literal 2f68 = 200004a0
2ec4 ldrb      r2, [r2, #0xb]
2ec6 beq       #0x800564e
~~~

## 0x2ec2 0x200004a0
~~~text
2ec2 ldr       r2, [pc, #0xa4] ; literal 2f68 = 200004a0
2ec4 ldrb      r2, [r2, #0xb]
2ec6 beq       #0x800564e
2ec8 orr       r2, r2, #0x40
2ecc b         #0x8005652
2ece bic       r2, r2, #0x40
2ed2 strb      r2, [r1, #0xb]
2ed4 ldrb      r2, [r0]
2ed6 lsls      r2, r2, #0x1e
2ed8 ldrb      r2, [r1, #0xb]
2eda bpl       #0x8005662
2edc orr       r2, r2, #0x20
2ee0 b         #0x8005666
2ee2 bic       r2, r2, #0x20
2ee6 strb      r2, [r1, #0xb]
2ee8 ldrb      r2, [r0]
2eea lsls      r2, r2, #0x1d
2eec ldrb      r2, [r1, #0xb]
2eee bpl       #0x8005676
2ef0 orr       r2, r2, #0x10
2ef4 b         #0x800567a
2ef6 bic       r2, r2, #0x10
2efa strb      r2, [r1, #0xb]
2efc ldrb      r2, [r0]
2efe lsls      r2, r2, #0x1c
2f00 ldrb      r2, [r1, #0xb]
2f02 bpl       #0x800568a
2f04 orr       r2, r2, #4
2f08 b         #0x800568e
2f0a bic       r2, r2, #4
2f0e strb      r2, [r1, #0xb]
2f10 ldrb      r2, [r0]
2f12 lsls      r2, r2, #0x1b
2f14 ldrb      r2, [r1, #0xb]
2f16 bpl       #0x800569e
2f18 orr       r2, r2, #2
2f1c b         #0x80056a2
2f1e bic       r2, r2, #2
2f22 strb      r2, [r1, #0xb]
2f24 ldr       r3, [pc, #0x40] ; literal 2f68 = 200004a0
~~~

## 0x2f24 0x200004a0
~~~text
2f24 ldr       r3, [pc, #0x40] ; literal 2f68 = 200004a0
2f26 ldrb      r0, [r0, #1]
2f28 sub.w     r3, r3, #0xec
2f2c lsls      r2, r0, #0x18
2f2e ldrb      r0, [r3, #0x1b]
2f30 mov.w     r4, #0
2f34 bpl       #0x80056d8
2f36 ldrb      r2, [r3, #0x1a]
2f38 cbnz      r2, #0x80056cc
2f3a ldrb      r2, [r3, #0xd]
2f3c cmp       r2, #4
2f3e bhs       #0x80056c6
2f40 adds      r2, r2, #1
2f42 strb      r2, [r3, #0xd]
2f44 b         #0x80056c8
2f46 strb      r4, [r3, #0xd]
2f48 movs      r2, #1
2f4a strb      r2, [r3, #0x1a]
2f4c cmp       r0, #0
2f4e beq       #0x80056e6
2f50 ldrb      r0, [r1, #0xf]
2f52 orr       r0, r0, #8
2f56 b         #0x80056e4
2f58 strb      r4, [r3, #0x1a]
2f5a cmp       r0, #0
2f5c beq       #0x80056e6
2f5e ldrb      r0, [r1, #0xf]
2f60 bic       r0, r0, #8
2f64 strb      r0, [r1, #0xf]
2f66 pop       {r4, pc}
2f68 lsls      r0, r4, #0x12
2f6a movs      r0, #0
2f6c push      {r4, r5, r6, r7, lr}
2f6e ldr       r4, [pc, #0x7c] ; literal 2fec = 200004b4
2f70 movs      r3, #0x20
2f72 add.w     r5, r4, #0x14
2f76 strb      r3, [r4, #0xc]
2f78 strb      r3, [r4, #0xd]
2f7a strb      r3, [r4, #0xe]
2f7c strb      r3, [r4, #0xf]
2f7e strb      r3, [r4, #0x10]
2f80 strb      r3, [r4, #0x11]
2f82 strb      r3, [r4, #0x12]
2f84 strb      r3, [r5, #0xc]
2f86 strb      r3, [r5, #0xd]
~~~

## 0x2f6e 0x200004b4
~~~text
2f6e ldr       r4, [pc, #0x7c] ; literal 2fec = 200004b4
2f70 movs      r3, #0x20
2f72 add.w     r5, r4, #0x14
2f76 strb      r3, [r4, #0xc]
2f78 strb      r3, [r4, #0xd]
2f7a strb      r3, [r4, #0xe]
2f7c strb      r3, [r4, #0xf]
2f7e strb      r3, [r4, #0x10]
2f80 strb      r3, [r4, #0x11]
2f82 strb      r3, [r4, #0x12]
2f84 strb      r3, [r5, #0xc]
2f86 strb      r3, [r5, #0xd]
2f88 strb      r3, [r5, #0xe]
2f8a strb      r3, [r5, #0xf]
2f8c strb      r3, [r5, #0x10]
2f8e strb      r3, [r5, #0x11]
2f90 strb      r3, [r5, #0x12]
2f92 movs      r2, #1
2f94 b         #0x800573c
2f96 cmp       r1, #8
2f98 blo       #0x800571e
2f9a cmp       r2, #7
2f9c bhi       #0x800572a
2f9e adds      r6, r0, r2
2fa0 adds      r7, r4, r2
2fa2 ldrb      r6, [r6, #-0x1]
2fa6 strb      r6, [r7, #0xb]
2fa8 b         #0x8005738
2faa cmp       r2, r1
2fac bhs       #0x8005738
2fae adds      r6, r0, r2
2fb0 adds      r7, r5, r2
2fb2 ldrb      r6, [r6, #-0x1]
2fb6 strb      r6, [r7, #4]
2fb8 adds      r2, r2, #1
2fba uxtb      r2, r2
2fbc cmp       r2, r1
2fbe blo       #0x8005716
2fc0 movs      r2, #0
2fc2 cmp       r1, #0xc
2fc4 blo       #0x8005748
2fc6 movs      r1, #0xc
2fc8 ldr       r6, [pc, #0x20] ; literal 2fec = 200004b4
2fca ldr       r5, [pc, #0x24] ; literal 2ff0 = 2000113a
2fcc subs      r6, #0x56
2fce b         #0x800575e
2fd0 ldrb      r4, [r0, r2]
~~~

## 0x2fc8 0x200004b4
~~~text
2fc8 ldr       r6, [pc, #0x20] ; literal 2fec = 200004b4
2fca ldr       r5, [pc, #0x24] ; literal 2ff0 = 2000113a
2fcc subs      r6, #0x56
2fce b         #0x800575e
2fd0 ldrb      r4, [r0, r2]
2fd2 cbz       r4, #0x8005764
2fd4 strb      r4, [r5, r2]
2fd6 ldrb      r4, [r0, r2]
2fd8 strb      r4, [r6, r2]
2fda adds      r2, r2, #1
2fdc uxtb      r2, r2
2fde cmp       r2, r1
2fe0 blo       #0x8005750
2fe2 pop       {r4, r5, r6, r7, pc}
2fe4 strb      r3, [r5, r2]
2fe6 strb      r3, [r6, r2]
2fe8 b         #0x800575a
2fea movs      r0, r0
2fec lsls      r4, r6, #0x12
2fee movs      r0, #0
2ff0 asrs      r2, r7, #4
2ff2 movs      r0, #0
2ff4 push      {r4, lr}
2ff6 ldrb      r1, [r0]
2ff8 lsls      r4, r1, #0x1a
2ffa ldr       r1, [pc, #0xc0] ; literal 30bc = 200004a0
2ffc ldrb      r3, [r1, #0xf]
2ffe ldrb      r2, [r1, #0x12]
3000 bpl       #0x800578e
3002 orr       r3, r3, #0x10
3006 strb      r3, [r1, #0xf]
3008 orr       r2, r2, #4
300c b         #0x8005798
300e bic       r3, r3, #0x10
3012 strb      r3, [r1, #0xf]
3014 bic       r2, r2, #4
3018 strb      r2, [r1, #0x12]
301a ldrb      r2, [r0]
301c lsls      r2, r2, #0x19
301e ldrb      r2, [r1, #0xf]
3020 bpl       #0x80057b0
3022 orr       r2, r2, #8
3026 strb      r2, [r1, #0xf]
3028 ldrb      r2, [r1, #0x12]
~~~

## 0x2ffa 0x200004a0
~~~text
2ffa ldr       r1, [pc, #0xc0] ; literal 30bc = 200004a0
2ffc ldrb      r3, [r1, #0xf]
2ffe ldrb      r2, [r1, #0x12]
3000 bpl       #0x800578e
3002 orr       r3, r3, #0x10
3006 strb      r3, [r1, #0xf]
3008 orr       r2, r2, #4
300c b         #0x8005798
300e bic       r3, r3, #0x10
3012 strb      r3, [r1, #0xf]
3014 bic       r2, r2, #4
3018 strb      r2, [r1, #0x12]
301a ldrb      r2, [r0]
301c lsls      r2, r2, #0x19
301e ldrb      r2, [r1, #0xf]
3020 bpl       #0x80057b0
3022 orr       r2, r2, #8
3026 strb      r2, [r1, #0xf]
3028 ldrb      r2, [r1, #0x12]
302a orr       r2, r2, #0x10
302e b         #0x80057bc
3030 bic       r2, r2, #8
3034 strb      r2, [r1, #0xf]
3036 ldrb      r2, [r1, #0x12]
3038 bic       r2, r2, #0x10
303c strb      r2, [r1, #0x12]
303e ldrb      r2, [r0]
3040 lsls      r2, r2, #0x18
3042 ldrb      r2, [r1, #0x12]
3044 bpl       #0x80057cc
3046 orr       r2, r2, #8
304a b         #0x80057d0
304c bic       r2, r2, #8
3050 strb      r2, [r1, #0x12]
3052 ldrb      r2, [r0]
3054 lsls      r3, r2, #0x1f
3056 ldr       r2, [pc, #0x64] ; literal 30bc = 200004a0
3058 ldrb      r2, [r2, #0xb]
305a beq       #0x80057e2
~~~

## 0x3056 0x200004a0
~~~text
3056 ldr       r2, [pc, #0x64] ; literal 30bc = 200004a0
3058 ldrb      r2, [r2, #0xb]
305a beq       #0x80057e2
305c orr       r2, r2, #0x40
3060 b         #0x80057e6
3062 bic       r2, r2, #0x40
3066 strb      r2, [r1, #0xb]
3068 ldrb      r2, [r0]
306a lsls      r2, r2, #0x1e
306c ldrb      r2, [r1, #0xb]
306e bpl       #0x80057f6
3070 orr       r2, r2, #0x20
3074 b         #0x80057fa
3076 bic       r2, r2, #0x20
307a strb      r2, [r1, #0xb]
307c ldrb      r2, [r0]
307e lsls      r2, r2, #0x1d
3080 ldrb      r2, [r1, #0xb]
3082 bpl       #0x800580a
3084 orr       r2, r2, #0x10
3088 b         #0x800580e
308a bic       r2, r2, #0x10
308e strb      r2, [r1, #0xb]
3090 ldrb      r2, [r0]
3092 lsls      r2, r2, #0x1c
3094 ldrb      r2, [r1, #0xb]
3096 bpl       #0x800581e
3098 orr       r2, r2, #4
309c b         #0x8005822
309e bic       r2, r2, #4
30a2 strb      r2, [r1, #0xb]
30a4 ldrb      r0, [r0]
30a6 lsls      r0, r0, #0x1b
30a8 uxtb      r0, r2
30aa bpl       #0x8005832
30ac orr       r0, r0, #2
30b0 b         #0x8005836
30b2 bic       r0, r0, #2
30b6 strb      r0, [r1, #0xb]
30b8 pop       {r4, pc}
~~~

## 0x3550 TX call
~~~text
3550 b.w       #0x8004bdc
3554 bic       r0, r0, #1
3558 b         #0x8005cc8
355a movs      r0, r0
355c lsls      r0, r6, #0x13
355e movs      r0, #0
3560 lsls      r4, r6, #0xe
3562 movs      r0, #0
3564 ldrb      r1, [r0]
3566 ldr       r2, [pc, #0x14] ; literal 357c = 200003b4
3568 and       r1, r1, #0x7f
356c cmp       r1, #0x18
356e bhs       #0x8005cf2
3570 strb      r1, [r2, #7]
3572 ldrb      r0, [r0, #1]
3574 cmp       r0, #0x3c
3576 bhs       #0x8005cfa
3578 strb      r0, [r2, #8]
357a bx        lr
357c lsls      r4, r6, #0xe
357e movs      r0, #0
3580 push      {r4, lr}
3582 ldrb      r0, [r0]
3584 cmp       r0, #0x31
3586 beq       #0x8005d18
3588 cmp       r0, #0xd9
358a bne       #0x8005d26
358c bl        #0x8003134
3590 pop.w     {r4, lr}
3594 b.w       #0x80030f8
3598 movs      r2, #6
359a pop.w     {r4, lr}
359e ldr       r1, [pc, #8] ; literal 35a8 = 20000418
35a0 movs      r0, #0x31
35a2 b.w       #0x800357c
35a6 pop       {r4, pc}
35a8 lsls      r0, r3, #0x10
35aa movs      r0, #0
35ac ldr       r2, [pc, #0x34] ; literal 35e4 = 20000404
35ae ldrb      r3, [r0]
35b0 ldrb      r1, [r2]
35b2 cmp       r3, #0xe1
~~~

## 0x4eae 0x200004b4
~~~text
4eae ldr       r0, [pc, #0x28] ; literal 4ed8 = 200004b4
4eb0 b         #0x8007636
4eb2 ldr       r0, [pc, #0x24] ; literal 4ed8 = 200004b4
4eb4 adds      r0, #0x14
4eb6 bl        #0x8004bdc
4eba ldrh      r0, [r4, #0x32]
4ebc cmp       r0, #0xa
4ebe blo       #0x8007644
4ec0 movs      r0, #0
4ec2 strh      r0, [r4, #0x32]
4ec4 pop       {r4, pc}
4ec6 ldr       r0, [pc, #0x10] ; literal 4ed8 = 200004b4
4ec8 adds      r0, #0x28
4eca b         #0x8007636
4ecc ldr       r0, [pc, #8] ; literal 4ed8 = 200004b4
4ece subs      r0, #0x14
4ed0 b         #0x8007636
4ed2 movs      r0, r0
4ed4 lsls      r4, r6, #0xe
4ed6 movs      r0, #0
4ed8 lsls      r4, r6, #0x12
4eda movs      r0, #0
4edc subs      r0, r0, #1
4ede uxth      r0, r0
4ee0 bhs       #0x800765c
4ee2 bx        lr
4ee4 ldr       r0, [pc, #0xc4] ; literal 4fac = 200000eb
4ee6 push      {r4, lr}
4ee8 ldrb      r1, [r0]
4eea lsls      r1, r1, #0x18
4eec bpl       #0x800767a
4eee ldrb      r1, [r0]
4ef0 bic       r1, r1, #0x80
4ef4 strb      r1, [r0]
4ef6 bl        #0x80037d0
4efa ldr       r4, [pc, #0xb0] ; literal 4fac = 200000eb
4efc subs      r4, r4, #1
4efe ldrb      r0, [r4]
4f00 lsls      r0, r0, #0x1e
4f02 bpl       #0x8007690
4f04 ldrb      r0, [r4]
4f06 bic       r0, r0, #2
4f0a strb      r0, [r4]
4f0c bl        #0x80038a8
4f10 ldrb      r0, [r4]
~~~

## 0x4eb2 0x200004b4
~~~text
4eb2 ldr       r0, [pc, #0x24] ; literal 4ed8 = 200004b4
4eb4 adds      r0, #0x14
4eb6 bl        #0x8004bdc
4eba ldrh      r0, [r4, #0x32]
4ebc cmp       r0, #0xa
4ebe blo       #0x8007644
4ec0 movs      r0, #0
4ec2 strh      r0, [r4, #0x32]
4ec4 pop       {r4, pc}
4ec6 ldr       r0, [pc, #0x10] ; literal 4ed8 = 200004b4
4ec8 adds      r0, #0x28
4eca b         #0x8007636
4ecc ldr       r0, [pc, #8] ; literal 4ed8 = 200004b4
4ece subs      r0, #0x14
4ed0 b         #0x8007636
4ed2 movs      r0, r0
4ed4 lsls      r4, r6, #0xe
4ed6 movs      r0, #0
4ed8 lsls      r4, r6, #0x12
4eda movs      r0, #0
4edc subs      r0, r0, #1
4ede uxth      r0, r0
4ee0 bhs       #0x800765c
4ee2 bx        lr
4ee4 ldr       r0, [pc, #0xc4] ; literal 4fac = 200000eb
4ee6 push      {r4, lr}
4ee8 ldrb      r1, [r0]
4eea lsls      r1, r1, #0x18
4eec bpl       #0x800767a
4eee ldrb      r1, [r0]
4ef0 bic       r1, r1, #0x80
4ef4 strb      r1, [r0]
4ef6 bl        #0x80037d0
4efa ldr       r4, [pc, #0xb0] ; literal 4fac = 200000eb
4efc subs      r4, r4, #1
4efe ldrb      r0, [r4]
4f00 lsls      r0, r0, #0x1e
4f02 bpl       #0x8007690
4f04 ldrb      r0, [r4]
4f06 bic       r0, r0, #2
4f0a strb      r0, [r4]
4f0c bl        #0x80038a8
4f10 ldrb      r0, [r4]
4f12 lsls      r0, r0, #0x1d
4f14 bpl       #0x80076b6
~~~

## 0x4eb6 TX call
~~~text
4eb6 bl        #0x8004bdc
4eba ldrh      r0, [r4, #0x32]
4ebc cmp       r0, #0xa
4ebe blo       #0x8007644
4ec0 movs      r0, #0
4ec2 strh      r0, [r4, #0x32]
4ec4 pop       {r4, pc}
4ec6 ldr       r0, [pc, #0x10] ; literal 4ed8 = 200004b4
4ec8 adds      r0, #0x28
4eca b         #0x8007636
4ecc ldr       r0, [pc, #8] ; literal 4ed8 = 200004b4
4ece subs      r0, #0x14
4ed0 b         #0x8007636
4ed2 movs      r0, r0
4ed4 lsls      r4, r6, #0xe
4ed6 movs      r0, #0
4ed8 lsls      r4, r6, #0x12
4eda movs      r0, #0
4edc subs      r0, r0, #1
4ede uxth      r0, r0
4ee0 bhs       #0x800765c
4ee2 bx        lr
4ee4 ldr       r0, [pc, #0xc4] ; literal 4fac = 200000eb
4ee6 push      {r4, lr}
4ee8 ldrb      r1, [r0]
4eea lsls      r1, r1, #0x18
4eec bpl       #0x800767a
4eee ldrb      r1, [r0]
4ef0 bic       r1, r1, #0x80
4ef4 strb      r1, [r0]
4ef6 bl        #0x80037d0
4efa ldr       r4, [pc, #0xb0] ; literal 4fac = 200000eb
4efc subs      r4, r4, #1
4efe ldrb      r0, [r4]
4f00 lsls      r0, r0, #0x1e
4f02 bpl       #0x8007690
4f04 ldrb      r0, [r4]
4f06 bic       r0, r0, #2
4f0a strb      r0, [r4]
4f0c bl        #0x80038a8
4f10 ldrb      r0, [r4]
4f12 lsls      r0, r0, #0x1d
4f14 bpl       #0x80076b6
4f16 ldrb      r0, [r4]
~~~

## 0x4ec6 0x200004b4
~~~text
4ec6 ldr       r0, [pc, #0x10] ; literal 4ed8 = 200004b4
4ec8 adds      r0, #0x28
4eca b         #0x8007636
4ecc ldr       r0, [pc, #8] ; literal 4ed8 = 200004b4
4ece subs      r0, #0x14
4ed0 b         #0x8007636
4ed2 movs      r0, r0
4ed4 lsls      r4, r6, #0xe
4ed6 movs      r0, #0
4ed8 lsls      r4, r6, #0x12
4eda movs      r0, #0
4edc subs      r0, r0, #1
4ede uxth      r0, r0
4ee0 bhs       #0x800765c
4ee2 bx        lr
4ee4 ldr       r0, [pc, #0xc4] ; literal 4fac = 200000eb
4ee6 push      {r4, lr}
4ee8 ldrb      r1, [r0]
4eea lsls      r1, r1, #0x18
4eec bpl       #0x800767a
4eee ldrb      r1, [r0]
4ef0 bic       r1, r1, #0x80
4ef4 strb      r1, [r0]
4ef6 bl        #0x80037d0
4efa ldr       r4, [pc, #0xb0] ; literal 4fac = 200000eb
4efc subs      r4, r4, #1
4efe ldrb      r0, [r4]
4f00 lsls      r0, r0, #0x1e
4f02 bpl       #0x8007690
4f04 ldrb      r0, [r4]
4f06 bic       r0, r0, #2
4f0a strb      r0, [r4]
4f0c bl        #0x80038a8
4f10 ldrb      r0, [r4]
4f12 lsls      r0, r0, #0x1d
4f14 bpl       #0x80076b6
4f16 ldrb      r0, [r4]
4f18 bic       r0, r0, #4
4f1c strb      r0, [r4]
4f1e bl        #0x800379c
4f22 bl        #0x8007598
4f26 cmp       r0, #0x7f
4f28 bhs       #0x80076b0
~~~

## 0x4ecc 0x200004b4
~~~text
4ecc ldr       r0, [pc, #8] ; literal 4ed8 = 200004b4
4ece subs      r0, #0x14
4ed0 b         #0x8007636
4ed2 movs      r0, r0
4ed4 lsls      r4, r6, #0xe
4ed6 movs      r0, #0
4ed8 lsls      r4, r6, #0x12
4eda movs      r0, #0
4edc subs      r0, r0, #1
4ede uxth      r0, r0
4ee0 bhs       #0x800765c
4ee2 bx        lr
4ee4 ldr       r0, [pc, #0xc4] ; literal 4fac = 200000eb
4ee6 push      {r4, lr}
4ee8 ldrb      r1, [r0]
4eea lsls      r1, r1, #0x18
4eec bpl       #0x800767a
4eee ldrb      r1, [r0]
4ef0 bic       r1, r1, #0x80
4ef4 strb      r1, [r0]
4ef6 bl        #0x80037d0
4efa ldr       r4, [pc, #0xb0] ; literal 4fac = 200000eb
4efc subs      r4, r4, #1
4efe ldrb      r0, [r4]
4f00 lsls      r0, r0, #0x1e
4f02 bpl       #0x8007690
4f04 ldrb      r0, [r4]
4f06 bic       r0, r0, #2
4f0a strb      r0, [r4]
4f0c bl        #0x80038a8
4f10 ldrb      r0, [r4]
4f12 lsls      r0, r0, #0x1d
4f14 bpl       #0x80076b6
4f16 ldrb      r0, [r4]
4f18 bic       r0, r0, #4
4f1c strb      r0, [r4]
4f1e bl        #0x800379c
4f22 bl        #0x8007598
4f26 cmp       r0, #0x7f
4f28 bhs       #0x80076b0
4f2a movs      r0, #0x7e
4f2c bl        #0x80075b0
~~~

## 0x529a TX call
~~~text
529a b.w       #0x8004bdc
529e pop.w     {r0, r1, r2, r3, r4, r5, r6, r7, r8, pc}
52a2 movs      r0, r0
52a4 movs      r7, r5
52a6 movs      r0, #0
52a8 lsls      r3, r5, #3
52aa movs      r0, #0
52ac lsrs      r0, r0, #0x10
52ae ands      r1, r0
52b0 lsrs      r0, r0, #0x20
52b2 ands      r1, r0
52b4 lsrs      r4, r4, #0x11
52b6 movs      r0, #0
52b8 lsls      r4, r0, #0x10
52ba movs      r0, #0
52bc push      {r3, r4, r5, lr}
52be ldr       r4, [pc, #0x38] ; literal 52f8 = 40021000
52c0 movs      r0, #0
52c2 str       r0, [sp]
52c4 ldr       r0, [r4, #0x24]
52c6 lsrs      r0, r0, #0x18
52c8 strb.w    r0, [sp]
52cc ldr       r0, [r4, #0x24]
52ce lsrs      r0, r0, #0x10
52d0 strb.w    r0, [sp, #1]
52d4 ldr       r0, [r4, #0x24]
52d6 lsrs      r0, r0, #8
52d8 strb.w    r0, [sp, #2]
52dc ldr       r0, [r4, #0x24]
52de strb.w    r0, [sp, #3]
52e2 movs      r2, #4
52e4 mov       r1, sp
52e6 movs      r0, #0x67
52e8 bl        #0x800357c
52ec ldr       r0, [r4, #0x24]
52ee orr       r0, r0, #0x1000000
52f2 str       r0, [r4, #0x24]
52f4 pop       {r3, r4, r5, pc}
52f6 movs      r0, r0
52f8 asrs      r0, r0, #0x20
52fa ands      r2, r0
52fc ldr       r2, [pc, #0x38] ; literal 5338 = 2000004d
~~~

## Range 0x4e70
~~~text
4e70 b         #0x80075f8
4e72 ldm       r0!, {r3}
4e74 subs      r2, r2, #4
4e76 stm       r1!, {r3}
4e78 cmp       r2, #0
4e7a bne       #0x80075f2
4e7c bx        lr
4e7e bx        lr
4e80 movs      r0, #0
4e82 b         #0x8007608
4e84 stm       r1!, {r0}
4e86 subs      r2, r2, #4
4e88 cmp       r2, #0
4e8a bne       #0x8007604
4e8c bx        lr
4e8e movs      r0, r0
4e90 push      {r4, lr}
4e92 ldr       r4, [pc, #0x40] ; literal 4ed4 = 200003b4
4e94 ldrh      r0, [r4, #0x32]
4e96 adds      r0, r0, #1
4e98 uxth      r0, r0
4e9a strh      r0, [r4, #0x32]
4e9c cmp       r0, #2
4e9e beq       #0x800762e
4ea0 cmp       r0, #4
4ea2 beq       #0x8007632
4ea4 cmp       r0, #6
4ea6 beq       #0x8007646
4ea8 cmp       r0, #8
4eaa bne       #0x800763a
4eac b         #0x800764c
4eae ldr       r0, [pc, #0x28] ; literal 4ed8 = 200004b4
4eb0 b         #0x8007636
4eb2 ldr       r0, [pc, #0x24] ; literal 4ed8 = 200004b4
4eb4 adds      r0, #0x14
4eb6 bl        #0x8004bdc
4eba ldrh      r0, [r4, #0x32]
4ebc cmp       r0, #0xa
4ebe blo       #0x8007644
4ec0 movs      r0, #0
4ec2 strh      r0, [r4, #0x32]
4ec4 pop       {r4, pc}
4ec6 ldr       r0, [pc, #0x10] ; literal 4ed8 = 200004b4
4ec8 adds      r0, #0x28
4eca b         #0x8007636
4ecc ldr       r0, [pc, #8] ; literal 4ed8 = 200004b4
4ece subs      r0, #0x14
4ed0 b         #0x8007636
4ed2 movs      r0, r0
4ed4 lsls      r4, r6, #0xe
4ed6 movs      r0, #0
4ed8 lsls      r4, r6, #0x12
4eda movs      r0, #0
4edc subs      r0, r0, #1
4ede uxth      r0, r0
4ee0 bhs       #0x800765c
4ee2 bx        lr
4ee4 ldr       r0, [pc, #0xc4] ; literal 4fac = 200000eb
4ee6 push      {r4, lr}
4ee8 ldrb      r1, [r0]
4eea lsls      r1, r1, #0x18
4eec bpl       #0x800767a
4eee ldrb      r1, [r0]
4ef0 bic       r1, r1, #0x80
4ef4 strb      r1, [r0]
4ef6 bl        #0x80037d0
4efa ldr       r4, [pc, #0xb0] ; literal 4fac = 200000eb
4efc subs      r4, r4, #1
4efe ldrb      r0, [r4]
4f00 lsls      r0, r0, #0x1e
4f02 bpl       #0x8007690
4f04 ldrb      r0, [r4]
4f06 bic       r0, r0, #2
4f0a strb      r0, [r4]
4f0c bl        #0x80038a8
4f10 ldrb      r0, [r4]
4f12 lsls      r0, r0, #0x1d
4f14 bpl       #0x80076b6
4f16 ldrb      r0, [r4]
4f18 bic       r0, r0, #4
4f1c strb      r0, [r4]
4f1e bl        #0x800379c
4f22 bl        #0x8007598
4f26 cmp       r0, #0x7f
4f28 bhs       #0x80076b0
4f2a movs      r0, #0x7e
4f2c bl        #0x80075b0
4f30 movs      r0, #0xa
4f32 bl        #0x8003248
4f36 ldrb      r0, [r4]
4f38 lsls      r0, r0, #0x1c
4f3a bpl       #0x80076c8
4f3c ldrb      r0, [r4]
4f3e bic       r0, r0, #8
4f42 strb      r0, [r4]
4f44 bl        #0x8003894
4f48 ldrb      r0, [r4]
4f4a lsls      r0, r0, #0x1b
4f4c bpl       #0x80076da
4f4e ldrb      r0, [r4]
4f50 bic       r0, r0, #0x10
4f54 strb      r0, [r4]
4f56 bl        #0x8003774
4f5a ldrb      r0, [r4]
4f5c lsls      r0, r0, #0x1a
4f5e bpl       #0x80076ec
4f60 ldrb      r0, [r4]
4f62 bic       r0, r0, #0x20
4f66 strb      r0, [r4]
4f68 bl        #0x8003854
4f6c ldrb      r0, [r4]
4f6e lsls      r0, r0, #0x19
4f70 bpl       #0x80076fe
4f72 ldrb      r0, [r4]
4f74 bic       r0, r0, #0x40
4f78 strb      r0, [r4]
4f7a bl        #0x8003890
4f7e ldrb      r0, [r4]
4f80 lsls      r0, r0, #0x18
4f82 bpl       #0x8007710
4f84 ldrb      r0, [r4]
4f86 bic       r0, r0, #0x80
4f8a strb      r0, [r4]
4f8c bl        #0x80037dc
4f90 bl        #0x8002ce0
4f94 movs      r0, #0
4f96 bl        #0x8002d7c
4f9a bl        #0x8003550
4f9e movs      r0, #0
4fa0 bl        #0x8003248
4fa4 pop.w     {r4, lr}
4fa8 b.w       #0x8003fd8
4fac lsls      r3, r5, #3
~~~

## Range 0x2e60
~~~text
2e60 push      {r4, lr}
2e62 ldrb      r1, [r0]
2e64 lsls      r4, r1, #0x1a
2e66 ldr       r1, [pc, #0x100] ; literal 2f68 = 200004a0
2e68 ldrb      r3, [r1, #0x12]
2e6a ldrb      r2, [r1, #0xf]
2e6c bpl       #0x80055fa
2e6e orr       r3, r3, #4
2e72 strb      r3, [r1, #0x12]
2e74 orr       r2, r2, #0x10
2e78 b         #0x8005604
2e7a bic       r3, r3, #4
2e7e strb      r3, [r1, #0x12]
2e80 bic       r2, r2, #0x10
2e84 strb      r2, [r1, #0xf]
2e86 ldrb      r2, [r0]
2e88 lsls      r2, r2, #0x19
2e8a ldrb      r2, [r1, #0x12]
2e8c bpl       #0x800561c
2e8e orr       r2, r2, #0x10
2e92 strb      r2, [r1, #0x12]
2e94 ldrb      r2, [r1, #0xf]
2e96 orr       r2, r2, #8
2e9a b         #0x8005628
2e9c bic       r2, r2, #0x10
2ea0 strb      r2, [r1, #0x12]
2ea2 ldrb      r2, [r1, #0xf]
2ea4 bic       r2, r2, #8
2ea8 strb      r2, [r1, #0xf]
2eaa ldrb      r2, [r0]
2eac lsls      r2, r2, #0x18
2eae ldrb      r2, [r1, #0x12]
2eb0 bpl       #0x8005638
2eb2 orr       r2, r2, #8
2eb6 b         #0x800563c
2eb8 bic       r2, r2, #8
2ebc strb      r2, [r1, #0x12]
2ebe ldrb      r2, [r0]
2ec0 lsls      r3, r2, #0x1f
2ec2 ldr       r2, [pc, #0xa4] ; literal 2f68 = 200004a0
2ec4 ldrb      r2, [r2, #0xb]
2ec6 beq       #0x800564e
2ec8 orr       r2, r2, #0x40
2ecc b         #0x8005652
2ece bic       r2, r2, #0x40
2ed2 strb      r2, [r1, #0xb]
2ed4 ldrb      r2, [r0]
2ed6 lsls      r2, r2, #0x1e
2ed8 ldrb      r2, [r1, #0xb]
2eda bpl       #0x8005662
2edc orr       r2, r2, #0x20
2ee0 b         #0x8005666
2ee2 bic       r2, r2, #0x20
2ee6 strb      r2, [r1, #0xb]
2ee8 ldrb      r2, [r0]
2eea lsls      r2, r2, #0x1d
2eec ldrb      r2, [r1, #0xb]
2eee bpl       #0x8005676
2ef0 orr       r2, r2, #0x10
2ef4 b         #0x800567a
2ef6 bic       r2, r2, #0x10
2efa strb      r2, [r1, #0xb]
2efc ldrb      r2, [r0]
2efe lsls      r2, r2, #0x1c
2f00 ldrb      r2, [r1, #0xb]
2f02 bpl       #0x800568a
2f04 orr       r2, r2, #4
2f08 b         #0x800568e
2f0a bic       r2, r2, #4
2f0e strb      r2, [r1, #0xb]
2f10 ldrb      r2, [r0]
2f12 lsls      r2, r2, #0x1b
2f14 ldrb      r2, [r1, #0xb]
2f16 bpl       #0x800569e
2f18 orr       r2, r2, #2
2f1c b         #0x80056a2
2f1e bic       r2, r2, #2
2f22 strb      r2, [r1, #0xb]
2f24 ldr       r3, [pc, #0x40] ; literal 2f68 = 200004a0
2f26 ldrb      r0, [r0, #1]
2f28 sub.w     r3, r3, #0xec
2f2c lsls      r2, r0, #0x18
2f2e ldrb      r0, [r3, #0x1b]
2f30 mov.w     r4, #0
2f34 bpl       #0x80056d8
2f36 ldrb      r2, [r3, #0x1a]
2f38 cbnz      r2, #0x80056cc
2f3a ldrb      r2, [r3, #0xd]
2f3c cmp       r2, #4
2f3e bhs       #0x80056c6
2f40 adds      r2, r2, #1
2f42 strb      r2, [r3, #0xd]
2f44 b         #0x80056c8
2f46 strb      r4, [r3, #0xd]
2f48 movs      r2, #1
2f4a strb      r2, [r3, #0x1a]
2f4c cmp       r0, #0
2f4e beq       #0x80056e6
2f50 ldrb      r0, [r1, #0xf]
2f52 orr       r0, r0, #8
2f56 b         #0x80056e4
2f58 strb      r4, [r3, #0x1a]
2f5a cmp       r0, #0
2f5c beq       #0x80056e6
2f5e ldrb      r0, [r1, #0xf]
2f60 bic       r0, r0, #8
2f64 strb      r0, [r1, #0xf]
2f66 pop       {r4, pc}
2f68 lsls      r0, r4, #0x12
2f6a movs      r0, #0
2f6c push      {r4, r5, r6, r7, lr}
2f6e ldr       r4, [pc, #0x7c] ; literal 2fec = 200004b4
2f70 movs      r3, #0x20
2f72 add.w     r5, r4, #0x14
2f76 strb      r3, [r4, #0xc]
2f78 strb      r3, [r4, #0xd]
2f7a strb      r3, [r4, #0xe]
2f7c strb      r3, [r4, #0xf]
2f7e strb      r3, [r4, #0x10]
2f80 strb      r3, [r4, #0x11]
2f82 strb      r3, [r4, #0x12]
2f84 strb      r3, [r5, #0xc]
2f86 strb      r3, [r5, #0xd]
2f88 strb      r3, [r5, #0xe]
2f8a strb      r3, [r5, #0xf]
2f8c strb      r3, [r5, #0x10]
2f8e strb      r3, [r5, #0x11]
2f90 strb      r3, [r5, #0x12]
2f92 movs      r2, #1
2f94 b         #0x800573c
2f96 cmp       r1, #8
2f98 blo       #0x800571e
2f9a cmp       r2, #7
2f9c bhi       #0x800572a
2f9e adds      r6, r0, r2
~~~

