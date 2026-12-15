.section .text
.code32
.extern i386_exception_dispatch
.extern i386_syscall_dispatch
.extern ring3_saved_esp
.extern ring3_exit_code

.macro ISR_NOERR n
.global i386_isr\n
 i386_isr\n:
    pushl $0
    pushl $\n
    jmp i386_exception_common
.endm
.macro ISR_ERR n
.global i386_isr\n
 i386_isr\n:
    pushl $\n
    jmp i386_exception_common
.endm
ISR_NOERR 0
ISR_NOERR 1
ISR_NOERR 2
ISR_NOERR 3
ISR_NOERR 4
ISR_NOERR 5
ISR_NOERR 6
ISR_NOERR 7
ISR_ERR 8
ISR_NOERR 9
ISR_ERR 10
ISR_ERR 11
ISR_ERR 12
ISR_ERR 13
ISR_ERR 14
ISR_NOERR 15
ISR_NOERR 16
ISR_ERR 17
ISR_NOERR 18
ISR_NOERR 19
ISR_NOERR 20
ISR_ERR 21
ISR_NOERR 22
ISR_NOERR 23
ISR_NOERR 24
ISR_NOERR 25
ISR_NOERR 26
ISR_NOERR 27
ISR_NOERR 28
ISR_ERR 29
ISR_ERR 30
ISR_NOERR 31

i386_exception_common:
    cld
    pushal
    movw $0x10, %ax
    movw %ax, %ds
    movw %ax, %es
    movl 32(%esp), %eax       /* vector after pushal */
    movl 36(%esp), %ebx       /* error code */
    movl 40(%esp), %ecx       /* eip */
    movl 44(%esp), %edx       /* cs */
    pushl %edx
    pushl %ecx
    pushl %ebx
    pushl %eax
    call i386_exception_dispatch
    addl $16, %esp
    testl %eax, %eax
    jnz i386_user_fault_return
    popal
    addl $8, %esp
    iret

i386_user_fault_return:
    movw $0x10, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %fs
    movw %ax, %gs
    movl ring3_saved_esp, %esp
    ret

.global i386_isr128
i386_isr128:
    cld
    pushal
    movw $0x10, %ax
    movw %ax, %ds
    movw %ax, %es
    pushl %esp
    call i386_syscall_dispatch
    addl $4, %esp

    /* Exit is handled by returning directly to the saved kernel stack. */
    cmpl $0xA2E00001, 28(%esp)
    je i386_syscall_exit

    /*
     * Restore the user data selectors without destroying the syscall result.
     * AX is part of EAX, which carries the return value back to Ring 3.
     */
    popal
    pushl %eax
    movw $0x23, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %fs
    movw %ax, %gs
    popl %eax
    iret

i386_syscall_exit:
    movw $0x10, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %fs
    movw %ax, %gs
    movl ring3_saved_esp, %esp
    ret

.global i386_enter_user
.global ring3_saved_esp
.type i386_enter_user,@function
/* cdecl(entry, user_stack): save kernel ESP, build IRET frame */
i386_enter_user:
    movl %esp, ring3_saved_esp
    movl 4(%esp), %eax
    movl 8(%esp), %edx
    movw $0x23, %cx
    movw %cx, %ds
    movw %cx, %es
    movw %cx, %fs
    movw %cx, %gs
    pushl $0x23
    pushl %edx
    pushfl
    popl %ecx
    andl $0xFFFFBFFF, %ecx
    andl $0xFFFFFDFF, %ecx   /* Keep IF clear: keyboard input is polled. */
    orl $0x2, %ecx
    pushl %ecx
    pushl $0x1B
    pushl %eax
    iret

.section .note.GNU-stack,"",@progbits
