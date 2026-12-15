.section .text
.code32
.global i386_load_gdt
.global i386_load_tr
.type i386_load_gdt,@function
i386_load_gdt:
    movl 4(%esp), %eax
    lgdt (%eax)
    ljmp $0x08, $1f
1:
    movw $0x10, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %ss
    movw %ax, %fs
    movw %ax, %gs
    ret
.type i386_load_tr,@function
i386_load_tr:
    movw 4(%esp), %ax
    ltr %ax
    ret
.section .note.GNU-stack,"",@progbits
