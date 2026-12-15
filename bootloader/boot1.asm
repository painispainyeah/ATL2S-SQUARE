BITS 16
ORG 0x7C00
STAGE2_OFF equ 0x8000
start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti
    mov [boot_drive], dl
    ; BIOS INT 13h read: AH=02, AL=8 sectors, CHS 0/0/2.
    mov ax, 0x0208
    mov bx, STAGE2_OFF
    mov cx, 0x0002
    xor dh, dh
    mov dl, [boot_drive]
    int 0x13
    jc disk_error
    mov dl, [boot_drive]
    jmp 0x0000:STAGE2_OFF
disk_error:
    mov si, error_text
.print:
    lodsb
    test al, al
    jz .halt
    mov ah, 0x0E
    mov bx, 0x0007
    int 0x10
    jmp .print
.halt:
    cli
    hlt
    jmp .halt
boot_drive db 0
error_text db 'ATL2S SQUARE: stage2 read error',0
times 510-($-$$) db 0
dw 0xAA55
