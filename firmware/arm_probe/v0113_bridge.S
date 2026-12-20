.syntax unified
.cpu cortex-m4
.thumb
.section .text.n12_v0113_bridge,"ax",%progbits
.p2align 1
.global n12_v0113_bridge
.type n12_v0113_bridge,%function
.thumb_func
n12_v0113_bridge:
    push.w {r0-r3, r12, lr}
    bl n12_v0113_observe_record
    pop.w {r0-r3, r12, lr}
    b.w n12_v0113_stock_dispatch
.size n12_v0113_bridge, .-n12_v0113_bridge
