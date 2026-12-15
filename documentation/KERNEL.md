# SQUARE kernel architecture

ATL2S SQUARE is a freestanding 32-bit i386 kernel entered by the custom BIOS second-stage loader.

## Entry contract

The linker produces a flat kernel binary linked for physical address `0x10000`. The second stage has already switched the CPU into 32-bit protected mode and initialized a stack.

At entry:

- `EAX` contains the A2BP signature `0x54423241`.
- `EBX` points to the packed A2BP boot-information block.
- The CPU is in 32-bit protected mode.
- The VGA text framebuffer is available at `0xB8000`.

The assembly entry in `kernel/arch/entry.asm` disables interrupts, establishes the kernel stack at `0x0009F000`, preserves the boot-information pointer, calls `initialize_storage()`, restores the pointer, and calls `kernel_main(boot)`. If the kernel main routine returns, the entry code halts in a loop.

Unlike HYPER's current entry, the SQUARE entry source does not perform the same A2BP field validation before subsystem initialization. Do not assume identical validation behavior across editions.

## Build model

The top-level Makefile uses:

- GCC/G++ with `-m32 -march=i386`.
- NASM to assemble the boot stages and 32-bit ELF entry object.
- GNU ld in i386 mode to link the kernel as a flat binary.
- A 448 KiB maximum kernel size check.
- A raw 1.44 MiB disk image assembled with `dd`.

The kernel is built freestanding, without exceptions, RTTI, stack protector, PIC/PIE, builtins, or a hosted standard library. Kernel code must not assume a normal userspace runtime.

## Source areas

| Source area | Responsibility |
|---|---|
| `bootloader/` | BIOS boot sector and second-stage loader |
| `kernel/arch/entry.asm` | 32-bit kernel entry and initial call sequence |
| `kernel/core/` | Main kernel routine and VGA console |
| `kernel/drivers/storage/` | Block-device interface, ATA PIO, storage initialization, and A2FS driver |
| `drivers/keyboard.cpp` | Keyboard input |
| `system/shell/` | Kernel-resident command shell |
| `formats/A2FS/` | A2FS on-disk structures and host utilities |

The Makefile lists the exact objects linked into `build/kernel.bin`. Treat that list as authoritative for the current build.

## Display and input

SQUARE currently uses VGA text memory rather than HYPER's UEFI GOP framebuffer. The boot handoff describes an 80-by-25 text display with 160 bytes per row.

Keyboard input is provided by the PS/2 keyboard driver. This is a narrow hardware target, not a general input subsystem.

## Storage architecture

The storage path is organized around a block-device abstraction and ATA PIO. Storage initialization is called from the assembly entry before `kernel_main`. The A2FS driver is built into the kernel.

The current README and shell expose an A2FS mount workflow, but this remains early implementation work. Device discovery, partition handling, mount behavior, and error recovery should be checked against the current source and tested image rather than inferred from the existence of the interface.

## Not implemented as a SQUARE feature

- HYPER's UEFI boot application and GOP handoff.
- HYPER's x86-64 Ring 3 transition and syscall ABI.
- A SQUARE A2EX executable loader.
- A complete hosted C/C++ runtime.
- Broad physical-hardware compatibility.

The A2EX directory is reserved for future SQUARE-side support; it does not mean SQUARE can currently launch HYPER A2EX applications.
