# SQUARE BIOS bootloader

This document describes the current first-stage and second-stage assembly sources in `bootloader/`.

## Disk image layout

The Makefile creates a 1.44 MiB raw floppy-style image named `build/SQUARE.img`:

| Image location | Contents |
|---|---|
| Sector 0 | 512-byte first-stage boot sector |
| Sectors 1–8 | 4096-byte second-stage loader |
| Sector 9 onward | Flat kernel image |

The current kernel limit is 448 KiB (896 sectors). The first stage loads eight sectors beginning at sector 2 to physical address `0x8000`, then transfers control to the second stage.

## Stage one: `boot1.asm`

The first stage is assembled as a raw 16-bit boot sector at `0x7C00`.

It initializes the real-mode segment registers and stack, saves the BIOS boot drive number from `DL`, and uses BIOS INT 13h CHS read services to load the second-stage image. On a read error it prints a short message through BIOS INT 10h and halts.

The final sector signature is `0xAA55`.

## Stage two: `stage2.asm`

The second stage is assembled as a raw binary at origin `0x8000`. It:

1. Queries BIOS disk geometry with INT 13h.
2. Reads the kernel one sector at a time using CHS reads, beginning at LBA 9.
3. Loads the flat kernel at physical address `0x10000`.
4. Enables the A20 gate through port `0x92`.
5. Loads a small GDT and sets the PE bit in `CR0`.
6. Enters 32-bit protected mode, installs flat data selectors, and sets a kernel stack.
7. Passes the A2BP signature in `EAX`, a pointer to the boot-information block in `EBX`, and jumps to `0x10000`.

The loader reads one sector per BIOS call to avoid track-boundary and 64 KiB DMA-boundary complications. It relies on BIOS CHS geometry and is not an LBA-extension loader.

## Kernel constraints

The current loader/build contract is deliberately simple:

- Kernel is a flat binary, not an ELF file.
- Link/load address is physical `0x10000`.
- Kernel starts at image LBA 9.
- Maximum kernel size is 448 KiB.
- CPU is in 32-bit protected mode at entry.
- Stack is initialized by stage two before the jump.
- `EAX` contains `0x54423241` (`A2BT`).
- `EBX` points to the packed boot-information structure.

Changing the linker address, stage-two load address, image sector offsets, or kernel size requires updating the loader and build rules together.

## A2BP fields

SQUARE identifies itself with platform 1 and boot mode 0 (BIOS). The current handoff includes VGA text memory at `0xB8000`, 80 columns, 25 rows, and a 160-byte row pitch. The memory-map fields are zero.

The common 72-byte structure is documented in [A2BP 1.0](A2BP-BOOT-PROTOCOL.md).

## Known limitations

- CHS geometry and BIOS INT 13h are assumed.
- No protected-mode disk driver is used by the bootloader.
- The kernel is limited to 448 KiB by the current image/build contract.
- The loader does not provide a firmware memory map.
- This is not a UEFI boot path or a general PC boot manager.
