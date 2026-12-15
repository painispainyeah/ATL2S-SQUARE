# SQUARE shell and storage guide

This page documents the current kernel-resident shell and the storage interfaces it calls.

## Shell behavior

The shell is compiled into the kernel. It reads keyboard input and calls the kernel console and A2FS interfaces directly. It is not a separate Ring 3 process.

The current command-line buffer is 256 bytes. File read/write operations use a 4096-byte static buffer. These are implementation limits, not promises of arbitrary-length input or file support.

## Command reference

| Command | Purpose |
|---|---|
| `help` | Print the command list |
| `about` | Show edition information |
| `version` | Show version information |
| `clear` | Clear the VGA text console |
| `echo TEXT` | Print text |
| `pwd` | Show current directory |
| `ls [PATH]` | List a directory |
| `cd PATH` | Change directory; bare `cd` returns to root |
| `mkdir PATH` | Create a directory |
| `rmdir PATH` | Remove an empty directory |
| `rmfil PATH` | Remove a file |
| `read PATH` | Read a file into the shell buffer and print it |
| `write PATH TEXT` | Create or overwrite a file with the supplied text |
| `a2fs` | Show filesystem status |
| `a2fs mount` | Attempt to mount A2FS from the available ATA block device |
| `a2fs unmount` | Unmount A2FS |
| `halt` | Halt the system |
| `reboot` | Request a reboot through the edition callback |

The shell parser is simple and whitespace-delimited. The `write` command splits the first token as the filename and treats the remainder of the line as file content. It does not provide shell quoting, pipes, environment variables, or command chaining.

## Storage path

The current storage components are:

1. Block-device abstraction.
2. ATA PIO implementation.
3. Storage initialization.
4. A2FS kernel driver.
5. Shell filesystem commands.

The current initialization path focuses on the primary IDE master. Do not assume support for arbitrary SATA/AHCI/NVMe controllers, USB storage, or partition discovery.

## A2FS

A2FS is the ATL2S native filesystem format. The current draft uses 4096-byte blocks, 128-byte inodes, 64-bit physical block addresses, inline extents with an external extent-tree design, and CRC32C for the superblock copies.

Version 1.0 has no journal. This is the current version's design decision; journaling may be considered in a later version.

The format draft is maintained at [A2FS 1.0 Draft](../formats/A2FS/A2FS-1.0-DRAFT.md). The draft contains explicitly unresolved areas, including extent-tree internal-node encoding and checksums for metadata blocks other than the superblocks. Do not treat it as a finalized interchange standard.

## FAT32 and A2EX status

FAT32 is a separate planned filesystem driver. It is not the A2FS format and should not be described as implemented merely because the project plans to support it.

SQUARE currently boots a flat kernel binary. It does not currently load A2EX user applications. The A2EX directory in the source tree is reserved for future support.

## Safe development workflow

- Keep a separate copy of every disk image used for write tests.
- Test mount, create, write, remove, and unmount behavior on disposable images.
- Do not assume a successful command implies crash-safe metadata updates.
- Check the current driver before relying on behavior described in a draft specification.
