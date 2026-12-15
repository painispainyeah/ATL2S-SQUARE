# SQUARE Build and Development

## Requirements

SQUARE is built from Linux with GNU Make, 32-bit GCC/G++, NASM, GNU binutils, and QEMU.

On Debian or Ubuntu:

```bash
sudo apt update
sudo apt install build-essential gcc-multilib g++-multilib \
  binutils nasm qemu-system-x86
```

## Build

```bash
git clone https://github.com/painispainyeah/ATL2S-SQUARE.git
cd ATL2S-SQUARE
make clean
make -j"$(nproc)"
```

The default build creates the bootable disk image and A2FS host tools.

Expected main outputs:

```text
build/
├── boot1.bin
├── stage2.bin
├── kernel.bin
└── SQUARE.img
```

The image is a raw 1.44 MiB disk image. The first-stage boot sector is at the start, stage two follows, and the kernel begins at sector 9.

## Run in QEMU

```bash
make run
```

The documented run command uses:

```bash
qemu-system-i386 -drive format=raw,file=build/SQUARE.img -m 16M
```

## Development constraints

- Keep the BIOS loader and i386 kernel as the authoritative SQUARE boot path.
- Preserve the shared A2BP structure when changing bootloader/kernel handoff.
- Track the kernel image-size limit when adding code or data.
- Test storage initialization separately from filesystem mounting.
- Keep A2FS host tools and kernel implementation consistent.
- Do not describe A2EX execution as available until a SQUARE loader and userspace path exist.

## Active work areas

The SQUARE issue tracker groups work around BIOS boot reliability, memory and interrupt infrastructure, A2FS storage integration, executable loading/userspace, input and hardware support, shell utilities, and automated boot testing.

See [open SQUARE issues](https://github.com/painispainyeah/ATL2S-SQUARE/issues).
