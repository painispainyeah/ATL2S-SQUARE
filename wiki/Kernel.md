# SQUARE Kernel Architecture

## Target

SQUARE is a freestanding 32-bit i386 kernel entered in protected mode by its BIOS second-stage loader.

The kernel is written primarily in C++ with NASM assembly for low-level entry support.

## Entry and memory assumptions

The current bootloader loads a flat kernel image at physical address `0x10000`. The current loader/build configuration allows approximately 448 KiB for the kernel image.

The kernel receives boot information from the loader through A2BP. The shared structure is 72 bytes in version 1.

## Current components

The documented implementation includes:

- 32-bit protected-mode entry.
- Kernel stack setup.
- VGA text console at physical address `0xB8000`.
- PS/2 keyboard input.
- Basic ATA PIO storage initialization.
- A2BP boot-information interface.
- Initial A2FS on-disk and kernel-driver integration.
- Interactive shell.

## Console and input

The current console uses VGA text mode rather than HYPER's UEFI GOP framebuffer. Keyboard input is provided through the PS/2 path.

The presence of these drivers does not imply support for every physical machine or controller configuration.

## Storage architecture

SQUARE has an ATA PIO block-device path and an in-progress A2FS kernel driver. Current initialization detects or initializes the primary IDE master. Partition discovery and automatic filesystem mounting are not yet part of the boot sequence.

The shell can request an A2FS mount when a compatible device and valid volume are available.

## Userspace status

SQUARE currently boots a flat kernel image. A SQUARE A2EX loader and Ring 3 userspace environment are not implemented. A2EX code in a shared formats directory or an architecture option in a host tool does not itself establish a working SQUARE executable ABI.

## Design boundary

SQUARE and HYPER share selected format definitions, not their execution environment. SQUARE remains i386/BIOS-specific; HYPER's UEFI handoff, x86-64 tables, Ring 3 transition, and syscall ABI must not be copied over as if they were architecture-neutral.
