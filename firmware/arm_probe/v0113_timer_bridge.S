.syntax unified
.cpu cortex-m4
.thumb
.section .text.n12_v0113_timer_bridge,"ax",%progbits
.p2align 1
.global n12_v0113_timer_bridge
.type n12_v0113_timer_bridge,%function
.thumb_func
n12_v0113_timer_bridge:
    push {r0, r1}
    ldr r0, =n12_v0113_ticks
    ldr r1, [r0]
    add.w r1, r1, #1
    str r1, [r0]
    pop {r0, r1}
    b.w n12_v0113_stock_timer_clear
.size n12_v0113_timer_bridge, .-n12_v0113_timer_bridge
.ltorg
