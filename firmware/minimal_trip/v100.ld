ENTRY(v100_main)
MEMORY {
 FLASH (rx) : ORIGIN = 0x08008000, LENGTH = 16K
 RAM (rw) : ORIGIN = 0x20000000, LENGTH = 0x26a8
}
SECTIONS {
 .text : { KEEP(*(.entry)) *(.text*) *(.rodata*) } > FLASH
 .ARM.exidx : { *(.ARM.exidx*) } > FLASH
 .data : { *(.data*) } > RAM AT> FLASH
 .bss (NOLOAD) : { *(.bss*) *(COMMON) } > RAM
 ASSERT(SIZEOF(.data) == 0, "V100 must not alter stock initialized RAM")
 ASSERT(SIZEOF(.bss) == 0, "V100 must not reserve stock RAM")
 ASSERT((v100_main & ~1) == ORIGIN(FLASH), "entry placement")
}
