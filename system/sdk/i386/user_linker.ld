ENTRY(_start)
SECTIONS
{
    . = 0x40000000;
    .text ALIGN(4096) : { *(.text.start) *(.text*) }
    .rodata ALIGN(4096) : { *(.rodata*) }
    .data ALIGN(4096) : { *(.data*) }
    .bss ALIGN(4096) : { *(COMMON) *(.bss*) }
    /DISCARD/ : { *(.comment) *(.eh_frame*) *(.note*) }
}
