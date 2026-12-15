BITS 32

GLOBAL _start

EXTERN kernel_main
EXTERN initialize_storage
EXTERN __bss_start
EXTERN __bss_end

SECTION .text

_start:
    cli

    ; Establish the bootstrap stack before touching C/C++ code.
    mov esp, 0x0009F000
    xor ebp, ebp

    ; The flat BIOS loader does not guarantee that the kernel's NOBITS
    ; section is zeroed. Clear BSS explicitly before using static state.
    mov edi, __bss_start
    mov ecx, __bss_end
    sub ecx, edi
    xor eax, eax
    cld
    rep stosb

    ; Preserve the boot information pointer across storage initialization.
    push ebx
    call initialize_storage
    pop ebx

    ; Pass A2BootInfo* to kernel_main.
    push ebx
    call kernel_main

.hang:
    cli
    hlt
    jmp .hang
