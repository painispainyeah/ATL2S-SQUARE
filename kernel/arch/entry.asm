
BITS 32

GLOBAL _start

EXTERN kernel_main
EXTERN initialize_storage

SECTION .text

_start:
    cli

    ; Set up the kernel stack.
    mov esp, 0x0009F000
    xor ebp, ebp

    ; Preserve the boot information pointer.
    push ebx

    ; Initialize ATA storage.
    call initialize_storage

    ; Restore the boot information pointer.
    pop ebx

    ; Pass A2BootInfo* to kernel_main.
    push ebx
    call kernel_main

.hang:
    cli
    hlt
    jmp .hang
