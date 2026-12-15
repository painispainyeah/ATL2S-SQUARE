.section .text
.code32
.global _start
.extern main
_start:
    cld
    xor %ebp,%ebp
    call main
    mov %eax,%ebx
    xor %eax,%eax
    int $0x80
1:
    hlt
    jmp 1b
.section .note.GNU-stack,"",@progbits
