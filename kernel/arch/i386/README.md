# SQUARE i386 Ring 3 subsystem

This patch adds a first static-user-process implementation for ATL2S SQUARE.

## Address-space layout

- Kernel identity map: `0x00000000` through `0x003FFFFF`, supervisor-only.
- User image: `0x40000000` through `0x401FFFFF` (2 MiB).
- User stack: `0x40200000` through `0x4020FFFF` (64 KiB).
- User selectors: code `0x1B`, data `0x23`.
- Kernel selectors: code `0x08`, data `0x10`, TSS `0x28`.
- System-call gate: `int 0x80`, DPL 3.

The first implementation supports one process at a time, static ELF32 `ET_EXEC`
images for `EM_386`, and A2EX architecture ID 1 / ABI 1. Dynamic linking,
interpreters, process scheduling, demand paging, and multiple independent address
spaces are not implemented.

## System calls

`int 0x80`, with syscall number in EAX and arguments in EBX, ECX, EDX:

| EAX | Operation | Arguments | Result |
|---:|---|---|---|
| 0 | Exit | EBX = exit code | Returns to shell |
| 1 | Write | EBX = user buffer, ECX = length | Bytes written |
| 2 | Read key | none | Character in EAX |
| 3 | Read file | EBX = path, ECX = buffer, EDX = capacity | Bytes read or negative error |
| 4 | Write file | EBX = path, ECX = buffer, EDX = length | 0 or negative error |
| 5 | Clear console | none | 0 |

Pointers are range-checked against the mapped user region. Applications should
use the exact fixed virtual addresses above and must be linked as static i386
executables with loadable segments beginning at `0x40000000`.

## Safety and integration notes

This is a minimal single-task Ring 3 foundation, not a complete process subsystem.
The kernel identity map is limited to the first 4 MiB, so all currently linked
kernel code/data/BSS and static user backing arrays must remain below that limit.
The bootloader's existing 448 KiB on-disk kernel limit still applies to the flat
kernel image. The Makefile includes the new architecture objects in that image.

Before treating this as production-ready, validate the boot path and page-table
placement in QEMU and on hardware. In particular, add a physical memory map,
proper page-frame allocation, PIC/APIC interrupt setup, guarded stacks, and a
richer fault/termination model before adding multitasking.
