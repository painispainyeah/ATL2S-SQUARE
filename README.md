# ATL2S SQUARE

**The 32-bit, legacy-BIOS edition of the ATL2S operating-system family.**

ATL2S SQUARE is a freestanding operating system targeting classic x86 PCs and the i386 architecture. It is built around a custom BIOS boot chain, a 32-bit protected-mode kernel, a command shell, keyboard and ATA storage support, and the shared ATL2S system formats.

SQUARE is the classic-PC counterpart to [ATL2S HYPER](https://github.com/painispainyeah/ATL2S-HYPER), the 64-bit UEFI edition.

> **Development status:** 0.2.0-dev  
> Experimental and actively under development. The current implementation is a small bootable system, not a complete desktop operating system.

## The ATL2S family

ATL2S is being developed as a family of operating-system editions for different hardware targets:

| Edition | Target | CPU architecture | Boot environment |
| --- | --- | --- | --- |
| **SQUARE** | Classic / legacy PCs | 32-bit i386 | Legacy BIOS |
| [HYPER](https://github.com/painispainyeah/ATL2S-HYPER) | Modern PCs | 64-bit x86-64 | UEFI |

The editions share the ATL2S design and format family, including A2BP and A2FS. Their bootloaders and architecture-specific kernel code are separate implementations.

## Current implementation

### BIOS bootloader

SQUARE uses a two-stage BIOS bootloader:

1. The first-stage boot sector loads the second stage using BIOS disk services.
2. The second stage reads the flat kernel image from disk using BIOS CHS reads.
3. It enables the A20 line, loads a GDT, enters 32-bit protected mode, and transfers control to the kernel.

The current loader targets a flat kernel linked at physical address `0x10000`. The kernel image is limited to 448 KiB by the current loader/build configuration.

### Kernel

- Freestanding 32-bit C++ kernel with NASM assembly entry.
- i386 protected-mode execution.
- VGA text-mode console at `0xB8000`.
- Kernel stack setup and boot-information handoff.
- Basic ATA PIO storage initialization.
- Shared ATL2S A2BP boot-information structure.

### Input and storage

- PS/2 keyboard input.
- ATA PIO block-device support.
- A2FS on-disk code and an in-progress kernel filesystem driver.
- Host-side A2FS formatting and inspection utilities.

Storage initialization currently detects/initializes the primary IDE master. Partition discovery and automatic filesystem mounting are not yet part of the boot sequence. A2FS can be requested from the shell with `a2fs mount` when a compatible ATA block device and valid A2FS volume are available.

### Command shell

The current shell provides:

| Command | Purpose |
| --- | --- |
| `help` | List available commands |
| `about` | Show edition information |
| `version` | Show version information |
| `clear` | Clear the VGA text console |
| `echo TEXT` | Print text |
| `pwd` | Show the current directory |
| `ls [PATH]` | List directory contents |
| `cd PATH` | Change directory |
| `mkdir PATH` | Create a directory |
| `rmdir PATH` | Remove an empty directory |
| `rmfil PATH` | Remove a file |
| `read PATH` | Read a file |
| `write PATH TEXT` | Create or overwrite a file |
| `a2fs` | Show A2FS status |
| `a2fs mount` | Mount A2FS from the available ATA block device |
| `a2fs unmount` | Unmount A2FS |
| `halt` | Halt the system |
| `reboot` | Request a reboot through the legacy keyboard controller |

Filesystem commands require A2FS to be mounted. The shell and filesystem are early implementations with small fixed-size buffers and other development limits.

## ATL2S formats
For the detailed BIOS boot, kernel, shell, and storage guides, see the [SQUARE documentation index](documentation/README.md).


### A2BP – ATL2S Boot Protocol

A2BP defines the boot-information structure shared by ATL2S bootloaders and kernels. Version 1 uses a packed 72-byte `A2BootInfo` structure containing platform and boot-mode identifiers, memory-map fields, and framebuffer information.

SQUARE currently identifies itself as platform 1 and BIOS boot mode 0. It supplies VGA text memory information and does not yet provide a memory map.

Specification: [`documentation/A2BP-BOOT-PROTOCOL.md`](documentation/A2BP-BOOT-PROTOCOL.md)

### A2FS – ATL2S File System

A2FS is the native filesystem format designed for the ATL2S family. The shared 1.0 draft specifies:

- 4096-byte blocks and 64-bit physical block addresses.
- Inode-based files and directories.
- Hybrid extent allocation.
- UTF-8, case-preserving filenames up to 255 bytes.
- CRC32C superblock checksums and a backup superblock.
- No journaling in version 1.0, with journaling left as a possible future feature.

SQUARE includes A2FS on-disk code, host utilities, and an in-progress kernel driver. The format and driver are prototypes, not a stable interchange standard. FAT32 support is a separate planned driver and is not currently implemented.

Specification: [`formats/A2FS/A2FS-1.0-DRAFT.md`](formats/A2FS/A2FS-1.0-DRAFT.md)

### A2EX – ATL2S Executable Format

A2EX is part of the wider ATL2S format family, but a SQUARE executable loader is not currently implemented. SQUARE's current bootloader loads a flat kernel binary; it does not load A2EX userspace programs.

The HYPER edition has the current experimental A2EX package loader.

## Repository layout

```text
ATL2S-SQUARE/
├── bootloader/
│   ├── boot1.asm
│   └── stage2.asm
├── documentation/
│   └── A2BP-BOOT-PROTOCOL.md
├── drivers/
│   └── keyboard.cpp
├── formats/
│   ├── A2EX/
│   └── A2FS/
│       ├── core/
│       ├── include/a2fs/
│       ├── tools/
│       └── A2FS-1.0-DRAFT.md
├── kernel/
│   ├── arch/
│   │   └── entry.asm
│   ├── core/
│   ├── drivers/storage/
│   ├── include/atl2s/
│   └── linker.ld
├── system/
│   └── shell/
└── Makefile
```

- `bootloader/`: BIOS boot sector and second-stage loader.
- `documentation/`: shared boot protocol documentation.
- `drivers/`: keyboard driver.
- `formats/A2FS/`: A2FS on-disk implementation, headers, and host utilities.
- `formats/A2EX/`: reserved for future SQUARE-side A2EX support.
- `kernel/arch/`: 32-bit kernel entry assembly.
- `kernel/core/`: kernel main routine and VGA console.
- `kernel/drivers/storage/`: ATA PIO, block-device, and A2FS code.
- `kernel/include/atl2s/`: kernel and boot protocol interfaces.
- `system/shell/`: command interpreter.

Build outputs are generated under `build/` and `formats/A2FS/build/`.

## Build and run

SQUARE is built from a Linux environment using GNU Make, GCC/G++, NASM, and QEMU.

### Requirements

- GNU Make.
- GCC and G++ with 32-bit compilation support (`-m32`).
- GNU Binutils with i386 ELF support.
- NASM.
- QEMU i386 system emulator.

On Debian or Ubuntu, the main packages are:

```bash
sudo apt update
sudo apt install build-essential gcc-multilib g++-multilib \
  binutils nasm qemu-system-x86
```

### Compile

```bash
git clone https://github.com/painispainyeah/ATL2S-SQUARE.git
cd ATL2S-SQUARE

make clean
make -j"$(nproc)"
```

The default build creates the bootable disk image and the A2FS host tools.

Main outputs:

```text
build/
├── boot1.bin
├── stage2.bin
├── kernel.bin
└── SQUARE.img
```

The disk image is a raw 1.44 MiB image. The current boot chain places the first-stage boot sector at the start of the image, the second stage after it, and the flat kernel beginning at sector 9.

### Run in QEMU

```bash
make run
```

This runs:

```bash
qemu-system-i386 -drive format=raw,file=build/SQUARE.img -m 16M
```

### A2FS host utilities

The default build also builds:

- `formats/A2FS/build/a2fs-mkfs` – create an A2FS volume image.
- `formats/A2FS/build/a2fs-inspect` – inspect an A2FS volume image.

Run either utility with `--help` or inspect its source for the current command-line arguments.

## Development roadmap

Areas for further development include:

- Completing the storage initialization and filesystem mount path.
- Improving A2FS consistency, error handling, and crash recovery.
- Adding FAT32 as a separate filesystem driver.
- Developing an A2EX loader and userspace environment for SQUARE.
- Expanding memory management and interrupt handling.
- Improving hardware compatibility beyond the current QEMU target.
- Adding native ATL2S system utilities and applications.

## Related project

[**ATL2S HYPER**](https://github.com/painispainyeah/ATL2S-HYPER) is the 64-bit x86-64 / UEFI edition of the ATL2S family.

---

**ATL2S SQUARE** · i386 · Legacy BIOS · C++ / NASM Assembly · 0.2.0-dev


## Wiki

The [SQUARE wiki](wiki/Home.md) contains BIOS bootloader, kernel, storage, shell, and development guides.
