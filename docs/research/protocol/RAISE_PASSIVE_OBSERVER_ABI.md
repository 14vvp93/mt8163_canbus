# Passive CAN observer: isolated ABI feasibility

Inputs: RAISE_CAN_RX_PIPELINE.md (recovered block 0x580), RAISE_FLASH_LAYOUT_FULL_IMAGE.md, RAISE_ARM_TELEMETRY_PROBE.md, firmware/arm_probe/telemetry_probe.c. No original executable changed.

At file 0x5A4 `08 46` is MOV r0,r1 (pointer to the 20-byte RX stack record); 0x5A6 `FF F7 C1 FF` is BL. Independently decoded the Thumb immediate: -126 bytes relative to PC+4, so flash 0x08002D26 calls 0x08002CAC (file 0x52C) and returns at 0x08002D2A. Consumer prologue PUSH {r4,lr}, SUB sp,#24 uses 32 bytes. The 0x580 sequence is local recovered evidence, not live device verification.

An isolated ABI wrapper was assembled with clang -target armv7m-none-eabi -mcpu=cortex-m3 -mthumb -c, inspected using llvm-objdump -dr and readelf -SW:

```asm
.syntax unified
.thumb
.text
.global observe_wrapper
.type observe_wrapper,%function
.thumb_func
observe_wrapper:
    push {r0,r1,r2,r3,r4,lr}
    mov r1,r0
    ldr r0,=probe_state
    movs r2,#20
    bl probe_observe
    ldmia sp!, {r0,r1,r2,r3,r4,lr}
    b.w original_dispatch
.size observe_wrapper, .-observe_wrapper
.ltorg
```

Result: 20 bytes instructions plus 4-byte state-pointer literal, 24 bytes .text. Relocations THM_CALL at +8, THM_JUMP24 at +0x10, ABS32 at +0x14. Wrapper passes existing probe ABI (state, raw record, 20), restores original r0-r4/LR before tail-branch; preserves 8-byte SP alignment assuming aligned caller. APSR and r12 are caller-clobbered under AAPCS; original dispatcher must not have a nonstandard dependency on these. Previous probe observe stack 24 bytes; wrapper adds 24, giving 48 additional bytes at deepest probe point (80 including CAN consumer, excluding scheduler/interrupt frames). Combined probe object text 210 + wrapper 24 = 234 bytes before linker padding, veneers or additional transport/reset code. Cache state is 27 bytes. These are static compilation bounds, not measured stack high-water or available SRAM.

Hypothetical placement at 0x08008000 is +0x52D6 relative to call PC+4 and within Thumb BL range. This is arithmetic only, not an allocated flash address. Startup zero-init ends at initial SP 0x200026A8; no safe RAM location established. State must be initialized before first observation and must not overlap stack, peripherals, queues or stock data. Must not reuse alignment gaps without lifetime proof. No physical flash size/erase layout or updater acceptance established. The object is unlinked and not executed; no actual firmware hook, patch, UART output, flashing, CAN transmission or live tests. Next: recover RAM references and stack boundary, validate target memory and updater before any integration.
