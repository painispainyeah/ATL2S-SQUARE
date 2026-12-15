# ATL2S SQUARE Roadmap

This document tracks intended development work for the 32-bit i386, legacy-BIOS edition of ATL2S.

It separates **planned features** from **known defects**. An item being listed here does not mean the current implementation is broken. Completion should be recorded only after the feature is implemented and tested.

## Status legend

- [x] Implemented: present in the repository's current documented implementation.
- [ ] Planned: intended work that is not yet complete.
- [ ] In progress: use this only when implementation has actually started.
- **Validation needed:** implementation exists, but its behaviour still needs broader or repeatable testing.

## 1. BIOS boot chain

- [x] First-stage BIOS boot sector.
- [x] Second-stage loader using BIOS disk services and CHS reads.
- [x] A20 enablement and transition to 32-bit protected mode.
- [x] Kernel handoff at the configured load address.
- [ ] Revisit the current 448 KiB kernel-image ceiling and define a larger-kernel loading strategy.
- [ ] Add stronger disk-read validation and useful boot failure diagnostics.
- [ ] Test boot behaviour with missing, malformed, and incompatible disk images.
- [ ] Document and validate supported BIOS and emulator configurations.

## 2. Kernel and architecture

- [x] Freestanding 32-bit i386 kernel entry.
- [x] VGA text-mode console.
- [x] Kernel stack setup and A2BP boot-information handoff.
- [x] Basic ATA PIO initialization.
- [ ] Expand physical and virtual memory management.
- [ ] Improve interrupt and exception handling.
- [ ] Add a timer and the foundations required for pre-emptive scheduling.
- [ ] Define process and privilege boundaries before introducing userspace applications.

## 3. Storage and A2FS

- [x] ATA PIO block-device path for the primary IDE master.
- [x] A2FS on-disk code and host-side formatting/inspection utilities.
- [x] Initial kernel filesystem driver and shell mount command.
- [ ] Add partition discovery.
- [ ] Improve device discovery and support for additional ATA devices/controllers.
- [ ] Complete and harden A2FS kernel operations.
- [ ] Add tests for file and directory creation, reading, writing, deletion, and remounting.
- [ ] Improve filesystem consistency checks and recovery behaviour.
- [ ] Add FAT32 as a separate filesystem driver.

A2FS 1.0 currently has no journaling. Journaling remains a possible later feature rather than an assumed existing capability.

## 4. Executables and userspace

- [x] Current kernel is built and loaded as a flat binary by the BIOS boot chain.
- [ ] Define the SQUARE executable-loading model.
- [ ] Implement SQUARE-side A2EX support if the shared format is retained for this target.
- [ ] Establish a userspace ABI and syscall interface.
- [ ] Add memory allocation and process lifecycle support.
- [ ] Add a basic userspace runtime and first native applications.

The current SQUARE bootloader does not load A2EX userspace programs. The HYPER executable loader is not automatically a SQUARE implementation.

## 5. Input and hardware

- [x] PS/2 keyboard input.
- [x] VGA text output.
- [x] Basic ATA PIO storage support.
- [ ] Improve keyboard handling and input buffering.
- [ ] Add timer support and broader interrupt-driven device handling.
- [ ] Expand storage-controller compatibility.
- [ ] Add USB support if it fits the target hardware and project scope.
- [ ] Document physical-hardware compatibility separately from QEMU support.

## 6. Shell and system utilities

- [x] Interactive command shell.
- [x] Basic command, directory, and file operations through the current A2FS path.
- [ ] Improve command parsing and error reporting.
- [ ] Add system diagnostics and storage inspection commands.
- [ ] Add native utilities as the kernel and userspace facilities mature.

## 7. Build, testing, and release quality

- [x] GNU Make build workflow.
- [x] Raw disk-image generation.
- [x] QEMU i386 run target.
- [ ] Make clean builds reproducible across documented Linux environments.
- [ ] Add automated boot-image and bootloader tests.
- [ ] Add A2FS regression tests for the SQUARE integration.
- [ ] Add repeatable QEMU smoke tests.
- [ ] Establish versioned development milestones and release criteria.

## Scope notes

- SQUARE targets 32-bit i386 systems using legacy BIOS.
- HYPER has its own separate roadmap and x86-64/UEFI implementation.
- This roadmap describes intended work, not a claim that every listed item is a current bug.
