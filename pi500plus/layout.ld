ENTRY(_start)
SECTIONS {
    . = 0x80000;
    .text : { KEEP(*(.text.entry)) *(.text*) }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) }
    .bss (NOLOAD) : ALIGN(16) {
        __bss_start = .;
        *(.bss*) *(COMMON)
        . = ALIGN(16);
        __bss_end = .;
    }
    .stack (NOLOAD) : { . += 64K; __stack_top = .; }
    ASSERT(__stack_top < 0x1000000, "boot workspace exceeds low memory budget")
    /DISCARD/ : { *(.comment) *(.eh_frame*) *(.note*) }
}
