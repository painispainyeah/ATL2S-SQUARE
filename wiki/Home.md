# ATL2S SQUARE Wiki

**ATL2S SQUARE** is the 32-bit i386, legacy-BIOS edition of the ATL2S operating-system family. It uses a custom two-stage BIOS loader and a freestanding protected-mode kernel.

> **Status:** 0.2.0-dev. Experimental development system.

## Start here

- [BIOS bootloader](Bootloader.md)
- [Kernel architecture](Kernel.md)
- [Storage and shell](Storage-and-Shell.md)
- [Build and development](Development.md)

## Edition boundaries

| Edition | CPU | Firmware |
|---|---|---|
| **SQUARE** | i386, 32-bit | Legacy BIOS |
| [HYPER](https://github.com/painispainyeah/ATL2S-HYPER) | x86-64, 64-bit | UEFI |

The editions share ATL2S design conventions and formats such as A2BP and A2FS. They do not share boot binaries or architecture-specific kernel implementations.

## Repository map

- `bootloader/`: first-stage boot sector and second-stage loader.
- `kernel/arch/`: 32-bit entry assembly.
- `kernel/core/`: kernel main routine and VGA console.
- `kernel/drivers/storage/`: ATA PIO, block-device, and A2FS path.
- `drivers/`: keyboard support.
- `formats/A2FS/`: filesystem implementation and host utilities.
- `system/shell/`: command interpreter.
- `documentation/`: boot protocol and subsystem documentation.

## Current scope

SQUARE currently boots a flat 32-bit kernel image. It does not currently have HYPER's Ring 3 A2EX execution path. Its bootloader, kernel memory assumptions, and device initialization are specific to legacy BIOS and i386.

For the current implementation and build instructions, see the [repository README](../README.md).
