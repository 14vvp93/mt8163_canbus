# Flash read helper cross-reference audit

Original image SHA256 checked by workflow. Halfword scan includes possible data false positives; indirect calls not covered.

~~~text
CALL 09c8 -> 45bc
09b0 movs r4, r2
09b2 movs r0, #0
09b4 push.w {r4, r5, r6, r7, r8, lr}
09b8 sub sp, #0x40
09ba movs r0, #0x86
09bc ldr.w r8, [pc, #0x6c]
09c0 strb.w r0, [sp]
09c4 movs r4, #0
09c6 mov r0, r8
09c8 bl #0x8006d3c
09cc uxtb r5, r0
09ce cmp r5, #0x1f
09d0 bls #0x8003154
09d2 movs r5, #0x1f
CALL 09de -> 45bc
09c6 mov r0, r8
09c8 bl #0x8006d3c
09cc uxtb r5, r0
09ce cmp r5, #0x1f
09d0 bls #0x8003154
09d2 movs r5, #0x1f
09d4 lsrs r6, r5, #2
09d6 add r7, sp, #0x20
09d8 b #0x800317a
09da add.w r0, r8, r4, lsl #2
09de bl #0x8006d3c
09e2 add.w r1, r7, r4, lsl #2
09e6 strb.w r0, [r7, r4, lsl #2]
CALL 37f8 -> 3840
37e0 movs r5, #0
37e2 ldr r7, [pc, #0x54]
37e4 ldr r6, [pc, #0x54]
37e6 movs r4, #0x40
37e8 mov.w r8, #0x5a5a5a5a
37ec mov.w sb, #-0x5a5a5a5b
37f0 add.w r0, r7, r4, lsl #6
37f4 movs r2, #0xd
37f6 ldr r1, [pc, #0x44]
37f8 bl #0x8005fc0
37fc ldr r0, [r6]
37fe cmp r0, r8
3800 bne #0x8005f9a
3802 ldr r0, [r6, #0x2c]
HELPER 45bc
45bc push {r4, lr}
45be mov r4, r0
45c0 bl #0x80062c4
45c4 ldr r4, [r4]
45c6 bl #0x80061c8
45ca mov r0, r4
45cc pop {r4, pc}
45ce cmp r1, #0
45d0 ldrh r1, [r0]
45d2 beq #0x8006d5a
45d4 orr r1, r1, #0x40
45d8 b #0x8006d5e
HELPER 3840
3840 push {r4, lr}
3842 movs r3, #0
3844 b #0x8005fd0
3846 ldm r0!, {r4}
3848 str.w r4, [r1, r3, lsl #2]
384c adds r3, r3, #1
384e uxtb r3, r3
3850 cmp r3, r2
3852 blo #0x8005fc6
3854 pop {r4, pc}
HELPER 0978
0978 push {r4, r5, lr}
097a sub sp, #0x24
097c movs r4, #0
097e movs r1, #0x1c
0980 mov r5, sp
0982 add r0, sp, #4
0984 bl #0x80029b2
0988 ldr r0, [pc, #0x20]
098a ldr r1, [pc, #0x24]
098c ldr r0, [r0]
098e str r0, [sp]
0990 ldrb r0, [r1, r4]
0992 adds r2, r5, r4
0994 adds r4, r4, #1
0996 uxtb r4, r4
0998 strb r0, [r2, #1]
099a cmp r4, #0x13
099c blo #0x8003110
099e movs r2, #0x14
09a0 mov r1, sp
09a2 movs r0, #0x69
09a4 bl #0x800357c
09a8 add sp, #0x24
09aa pop {r4, r5, pc}
09ac ldrb r4, [r6, #0xc]
09ae lsrs r0, r0, #0x20
09b0 movs r4, r2
09b2 movs r0, #0
09b4 push.w {r4, r5, r6, r7, r8, lr}
09b8 sub sp, #0x40
09ba movs r0, #0x86
09bc ldr.w r8, [pc, #0x6c]
09c0 strb.w r0, [sp]
09c4 movs r4, #0
09c6 mov r0, r8
09c8 bl #0x8006d3c
09cc uxtb r5, r0
09ce cmp r5, #0x1f
09d0 bls #0x8003154
09d2 movs r5, #0x1f
09d4 lsrs r6, r5, #2
09d6 add r7, sp, #0x20
09d8 b #0x800317a
09da add.w r0, r8, r4, lsl #2
09de bl #0x8006d3c
09e2 add.w r1, r7, r4, lsl #2
09e6 strb.w r0, [r7, r4, lsl #2]
09ea lsrs r2, r0, #8
09ec strb r2, [r1, #1]
09ee lsrs r2, r0, #0x10
09f0 lsrs r0, r0, #0x18
09f2 strb r2, [r1, #2]
09f4 adds r4, r4, #1
09f6 strb r0, [r1, #3]
09f8 uxtb r4, r4
09fa cmp r4, r6
09fc bls #0x800315a
09fe movs r0, #0
0a00 mov r1, sp
0a02 b #0x8003190
0a04 adds r2, r7, r0
0a06 adds r3, r1, r0
0a08 ldrb r2, [r2, #1]
0a0a adds r0, r0, #1
0a0c strb r2, [r3, #1]
0a0e uxtb r0, r0
0a10 cmp r0, r5
0a12 bls #0x8003184
0a14 add r0, r1
0a16 movs r2, #0
0a18 strb r2, [r0, #1]
0a1a adds r5, r5, #2
0a1c uxtb r2, r5
0a1e movs r0, #0x69
0a20 bl #0x800357c
0a24 add sp, #0x40
0a26 pop.w {r4, r5, r6, r7, r8, pc}
~~~

No device commands or firmware modifications.
