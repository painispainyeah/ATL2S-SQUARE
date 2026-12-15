; ATL2S SQUARE Classic second-stage BIOS loader.
; Loads a flat 32-bit kernel from LBA 9 to physical 0x10000, then enters
; 32-bit protected mode and jumps to 0x10000.
;
; This first implementation deliberately uses CHS BIOS reads for broad
; legacy compatibility. Kernel is limited to 448 KiB and must be a flat
; binary linked for physical address 0x10000.
BITS 16
ORG 0x8000

KERNEL_LOAD_SEG equ 0x1000
KERNEL_LOAD_OFF equ 0x0000
KERNEL_START_LBA equ 9
KERNEL_MAX_SECTORS equ 896       ; 896 * 512 = 448 KiB

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti
    mov [boot_drive], dl

    ; Query BIOS geometry: sectors/track in CL[5:0], heads = DH+1.
    mov ah, 0x08
    mov dl, [boot_drive]
    int 0x13
    jc geometry_error
    and cl, 0x3F
    mov [sectors_per_track], cl
    inc dh
    mov [head_count], dh

    ; Read kernel sector-by-sector to 1000:0000 onward. Reading one sector
    ; per call avoids track-boundary and 64 KiB DMA-boundary complications.
    mov dword [current_lba], KERNEL_START_LBA
    mov word [remaining], KERNEL_MAX_SECTORS
    mov ax, KERNEL_LOAD_SEG
    mov [dest_segment], ax

.read_next:
    cmp word [remaining], 0
    je kernel_loaded

    ; Convert LBA to CHS using BIOS-reported geometry.
    mov eax, [current_lba]
    xor edx, edx
    movzx ecx, byte [sectors_per_track]
    div ecx                         ; EAX = track number, EDX = sector index
    inc dl
    mov [chs_sector], dl

    xor edx, edx
    movzx ecx, byte [head_count]
    div ecx                         ; EAX = cylinder, EDX = head
    cmp eax, 1023
    ja geometry_error
    mov [chs_cylinder], ax
    mov [chs_head], dl

    ; BIOS CHS read, one sector into current destination segment.
    mov ax, [dest_segment]
    mov es, ax
    xor bx, bx
    mov ah, 0x02
    mov al, 1
    mov ch, byte [chs_cylinder]
    mov cl, [chs_sector]
    mov dh, [chs_head]
    mov dl, [boot_drive]
    int 0x13
    jc disk_error

    inc dword [current_lba]
    add word [dest_segment], 0x20    ; advance physical destination by 512 bytes
    dec word [remaining]
    jmp .read_next

kernel_loaded:
    cli
    ; Enable A20 through the fast A20 gate (port 0x92).
    in al, 0x92
    or al, 0x02
    and al, 0xFE
    out 0x92, al

    lgdt [gdt_descriptor]
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    jmp 0x08:protected_entry

geometry_error:
    mov si, geometry_text
    jmp print_error
disk_error:
    mov si, disk_text
print_error:
    mov ax, 0x0003
    int 0x10
.next:
    lodsb
    test al, al
    jz .stop
    mov ah, 0x0E
    mov bx, 0x0007
    int 0x10
    jmp .next
.stop:
    cli
    hlt
    jmp .stop

BITS 32
protected_entry:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x90000
    cld
    ; Boot contract: EAX = 'A2BT', EBX = pointer to boot info.
    ; This minimal Classic loader currently passes a compact fixed structure.
    mov eax, 0x54423241              ; ASCII bytes A2BT
    mov ebx, boot_info
    jmp 0x10000

BITS 16
boot_drive db 0
sectors_per_track db 0
head_count db 0
chs_sector db 0
chs_head db 0
chs_cylinder dw 0
current_lba dd 0
remaining dw 0
dest_segment dw 0
geometry_text db 'ATL2S Classic: unsupported BIOS disk geometry', 0
disk_text db 'ATL2S Classic: kernel read error', 0

align 8
gdt_start:
    dq 0x0000000000000000
    dq 0x00CF9A000000FFFF          ; 32-bit code, base 0, 4 KiB granularity
    dq 0x00CF92000000FFFF          ; 32-bit data, base 0, 4 KiB granularity
gdt_end:
gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

; Minimal A2BT boot information, shared layout documented in ../shared.
boot_info:
    dd 0x54423241                  ; signature: A2BT
    dd 1                           ; protocol version
    dd 1                           ; platform: SQUARE
    dd 0                           ; boot mode: BIOS
    dq 0                           ; memory map pointer (not available yet)
    dq 0                           ; memory map byte size
    dq 0                           ; memory descriptor size
    dd 0                           ; memory descriptor version
    dd 0                           ; reserved
    dq 0x000B8000                  ; framebuffer: VGA text memory
    dd 80                          ; framebuffer width (columns)
    dd 25                          ; framebuffer height (rows)
    dd 160                         ; framebuffer pitch (bytes per row)
    dd 4                           ; framebuffer format: 4 = VGA text
