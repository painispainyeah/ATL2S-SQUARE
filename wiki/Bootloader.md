# SQUARE BIOS Bootloader

## Overview

SQUARE uses a two-stage BIOS boot chain designed for classic x86 PCs and emulation.

1. The BIOS loads the first-stage boot sector.
2. Stage one loads the second-stage loader using BIOS disk services.
3. Stage two reads the flat kernel image using BIOS CHS reads.
4. The loader enables the A20 line and loads a Global Descriptor Table.
5. Stage two enters 32-bit protected mode.
6. Control transfers to the kernel entry point with the boot-information handoff.

## Disk image layout

The documented build produces a raw 1.44 MiB disk image. The current layout places:

- First-stage boot sector at the beginning of the image.
- Second-stage loader immediately after the first sector.
- Flat kernel beginning at sector 9.

The kernel is linked to load at physical address `0x10000`.

## Current loader constraints

The current bootloader/build configuration limits the kernel image to approximately 448 KiB. This is a practical constraint of the present loader and image layout, not a fundamental limit of i386.

The loader currently uses CHS reads. This is an early implementation with compatibility and capacity limitations compared with a more complete disk-loading design.

## Boot handoff

The loader passes the shared ATL2S A2BP boot-information structure to the kernel.

SQUARE currently identifies:

- Platform: 1.
- Boot mode: 0 (BIOS).
- Framebuffer: VGA text memory.
- Memory map: not currently supplied.

See [A2BP](https://github.com/painispainyeah/ATL2S-HYPER/blob/main/documentation/A2BP-BOOT-PROTOCOL.md) for the shared structure definition. SQUARE's own documentation should remain aligned with that structure.

## Source locations

- `bootloader/boot1.asm`: first-stage boot sector.
- `bootloader/stage2.asm`: second-stage loader.
- `kernel/arch/entry.asm`: protected-mode kernel entry.
- `kernel/linker.ld`: kernel link layout.

## Known boundaries

- This is a BIOS boot path, not a UEFI loader.
- The kernel is a flat binary, not an ELF application.
- A2EX userspace loading is not implemented in the current SQUARE path.
- Do not apply HYPER's x86-64 loader assumptions to SQUARE.
