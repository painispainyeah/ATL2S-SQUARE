# SQUARE documentation

This documentation covers **ATL2S SQUARE**, the 32-bit i386, legacy-BIOS edition of ATL2S.

SQUARE shares ATL2S format conventions with HYPER, but uses its own BIOS boot chain, protected-mode entry, VGA text console, and architecture-specific kernel implementation.

## Guides

- [BIOS bootloader](BOOTLOADER.md): boot sector, stage two, disk layout, CHS reads, and protected-mode transition.
- [Kernel architecture](KERNEL.md): 32-bit entry, boot handoff, kernel components, and linker assumptions.
- [Shell and storage](SHELL-AND-STORAGE.md): command reference, ATA PIO path, and A2FS status.
- [A2BP boot protocol](A2BP-BOOT-PROTOCOL.md): shared boot-information structure.
- [A2FS 1.0 draft](../formats/A2FS/A2FS-1.0-DRAFT.md): shared on-disk format draft.

## Scope

These pages describe the implementation present in this repository. They distinguish working code from incomplete drivers and planned features. They do not describe HYPER's UEFI loader or x86-64 Ring 3 environment.

SQUARE currently boots a flat 32-bit kernel image. It does not currently provide the HYPER A2EX userspace execution path. FAT32 is a separate planned filesystem driver, not part of the A2FS format.

## Build

See the [repository README](../README.md) for prerequisites, build commands, image layout, and QEMU invocation.

## Related edition

[ATL2S HYPER](https://github.com/painispainyeah/ATL2S-HYPER) is the x86-64 UEFI edition. The editions share formats and design goals, not boot binaries or architecture-specific kernel code.
